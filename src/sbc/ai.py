import asyncio
import inspect
import numpy as np
import sounddevice as sd
from google import genai
from google.genai import types

API_KEY = ""
MODEL = "gemini-4-live"

INSTRUCTION = (
    "Sei Aiko, assistente vocale del robot quadrupede NikQX1. "
    "Parla solo in italiano in modo chiaro, naturale e conciso. "
    "Quando l'utente chiede un movimento o un'azione fisica, DEVI chiamare la funzione perform(actions=[...]).\n"
    "Azioni valide consentite:\n"
    "- WALKING_F: cammina avanti (usa SEMPRE 'WALKING_F', mai 'walk' o 'forward')\n"
    "- WALKING_B: cammina indietro\n"
    "- ROTATION_CW: gira a destra\n"
    "- ROTATION_ACW: gira a sinistra\n"
    "- STOP: fermati\n"
    "- STANDING: alzati in piedi\n"
    "- LIE_DOWN: sdraiati\n"
    "- WAVE: saluta\n"
    "- PUSHUPS: flessioni\n"
    "- OCTOPUS: danza del polpo\n"
    "- PURRING: fusa\n"
    "- SWIMMING: nuoto\n"
)



def perform(actions: list[str]) -> dict:
    return {"status": "ok", "actions": actions}


class Ai:
    def __init__(self, out_queue=None, stop_event=None, tools=None, tool_handlers=None):
        self.out_queue = out_queue
        self.stop_event = stop_event
        self.tools = tools or [perform]
        self.handlers = tool_handlers or {"perform": perform}

    def _send(self, msg_type, data):
        if self.out_queue:
            self.out_queue.put({"source": "ai", "type": msg_type, "data": data})

    def run(self):
        try:
            asyncio.run(self._run_async())
        except KeyboardInterrupt:
            pass

    async def _run_async(self):
        client = genai.Client(api_key=API_KEY, http_options=types.HttpOptions(api_version="v1beta"))
        audio_q = asyncio.Queue(maxsize=30)
        speaker_q = asyncio.Queue()
        local_stop = asyncio.Event()

        config = types.LiveConnectConfig(
            response_modalities=["AUDIO"],
            system_instruction=INSTRUCTION,
            tools=self.tools,
            speech_config=types.SpeechConfig(
                voice_config=types.VoiceConfig(
                    prebuilt_voice_config=types.PrebuiltVoiceConfig(voice_name="Puck")
                )
            ),
            input_audio_transcription=types.AudioTranscriptionConfig(),
            output_audio_transcription=types.AudioTranscriptionConfig(),
        )

        async def stop_monitor():
            while not local_stop.is_set():
                if self.stop_event and self.stop_event.is_set():
                    local_stop.set()
                    break
                await asyncio.sleep(0.1)

        try:
            async with client.aio.live.connect(model=MODEL, config=config) as session:
                print("[AI] Aiko online.")
                tasks = [
                    asyncio.create_task(self._mic(session, audio_q, local_stop)),
                    asyncio.create_task(self._speaker(speaker_q, local_stop)),
                    asyncio.create_task(self._receiver(session, speaker_q, local_stop)),
                    asyncio.create_task(stop_monitor()),
                ]
                done, _ = await asyncio.wait(tasks, return_when=asyncio.FIRST_COMPLETED)
                for t in done:
                    if not t.cancelled() and t.exception():
                        exc = t.exception()
                        if "1000" not in str(exc):
                            raise exc
        except Exception as e:
            if "1000" not in str(e):
                self._send("error", str(e))
        finally:
            local_stop.set()
            for t in tasks:
                if not t.done():
                    t.cancel()
            if tasks:
                await asyncio.gather(*tasks, return_exceptions=True)
            await client.aio.aclose()
            print("[AI] Aiko arrestata.")

    async def _mic(self, session, audio_q, stop_event):
        loop = asyncio.get_running_loop()

        def callback(indata, frames, time_info, status):
            data = np.asarray(indata, dtype=np.int16).tobytes()
            loop.call_soon_threadsafe(lambda: audio_q.put_nowait(data) if not audio_q.full() else None)

        with sd.InputStream(samplerate=16000, channels=1, dtype="int16", blocksize=1280, callback=callback):
            while not stop_event.is_set():
                try:
                    data = await asyncio.wait_for(audio_q.get(), timeout=0.2)
                    await session.send_realtime_input(audio=types.Blob(data=data, mime_type="audio/pcm;rate=16000"))
                except asyncio.TimeoutError:
                    continue

    async def _speaker(self, speaker_q, stop_event):
        with sd.OutputStream(samplerate=24000, channels=1, dtype="int16") as stream:
            while not stop_event.is_set():
                try:
                    data = await asyncio.wait_for(speaker_q.get(), timeout=0.2)
                    audio = np.frombuffer(data, dtype=np.int16)
                    if len(audio):
                        await asyncio.to_thread(stream.write, audio)
                except asyncio.TimeoutError:
                    continue

    async def _receiver(self, session, speaker_q, stop_event):
        while not stop_event.is_set():
            async for response in session.receive():
                if stop_event.is_set():
                    break

                if getattr(response, "tool_call", None):
                    responses = []
                    for fc in response.tool_call.function_calls or []:
                        name = getattr(fc, "name", "")
                        args = getattr(fc, "args", {}) or {}
                        handler = self.handlers.get(name)
                        res = {"status": "ok"}
                        if handler:
                            try:
                                res = await handler(**args) if inspect.iscoroutinefunction(handler) else await asyncio.to_thread(handler, **args)
                            except Exception as ex:
                                res = {"error": str(ex)}
                        responses.append(types.FunctionResponse(id=fc.id, name=name, response=res if isinstance(res, dict) else {"res": res}))
                    if responses:
                        await session.send_tool_response(function_responses=responses)

                content = response.server_content
                if not content:
                    continue

                if content.interrupted:
                    while not speaker_q.empty():
                        speaker_q.get_nowait()

                if content.input_transcription and content.input_transcription.text:
                    self._send("user_transcription", content.input_transcription.text)

                if content.output_transcription and content.output_transcription.text:
                    self._send("ai_transcription", content.output_transcription.text)

                if content.model_turn:
                    for part in content.model_turn.parts:
                        if part.inline_data and part.inline_data.data:
                            await speaker_q.put(part.inline_data.data)

            await asyncio.sleep(0.02)


if __name__ == "__main__":
    Ai().run()
