#!/usr/bin/env python3
"""Adapter between the Wi-Fi chip (TCP frames) and the LLM (llm/), later ASR (asr/) and TTS (tts/).

Frame on the TCP link, both directions:  [type 1 B][length 2 B little endian][payload]
  SESSION_START  chip -> adapter   a wake word was heard, no payload
  SESSION_END    chip -> adapter   the chip left serving mode (15 s timeout), no payload
  TEXT_IN        chip -> adapter   one user sentence, UTF-8
  TEXT_OUT       adapter -> chip   a piece of the reply, UTF-8, sent as the LLM produces it
  DONE           adapter -> chip   the reply is complete, no payload
  AUDIO_UP       chip -> adapter   mic audio: [sequence 2 B little endian][PCM 16 kHz, 16 bit, mono]

A session runs from SESSION_START to SESSION_END. The conversation history lives
only inside it: every wake word starts from an empty history.
The mic audio of a session is played on this machine's default audio output and
saved as recordings/<date>_<time>.wav; a gap in the sequence counts as lost frames.
"""
import os
import socketserver
import struct
import subprocess
import time
import wave

from llm.qwen import MODEL, chat, load_model

LISTEN_ADDR = ("0.0.0.0", 9000)
SYSTEM_PROMPT = (
    "Bạn là trợ lý giọng nói trong nhà. "
    "Luôn trả lời bằng tiếng Việt, ngắn gọn, tối đa hai câu."
)
HISTORY_MAX = 10        # messages kept inside one session

SESSION_START = 0x01
SESSION_END = 0x02
TEXT_IN = 0x10
TEXT_OUT = 0x11
DONE = 0x12
AUDIO_UP = 0x20

HEADER = struct.Struct("<BH")
SEQUENCE = struct.Struct("<H")

SAMPLE_RATE = 16000
RECORD_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "recordings")
PLAYER = ["pacat", "--playback", "--format=s16le", f"--rate={SAMPLE_RATE}", "--channels=1", "--latency-msec=60"]


def read_exact(sock, size):
    """Read exactly size bytes; None when the peer closed the connection."""
    data = b""
    while len(data) < size:
        part = sock.recv(size - len(data))
        if not part:
            return None
        data += part
    return data


def read_frame(sock):
    """Return (type, payload), or None when the peer closed the connection."""
    header = read_exact(sock, HEADER.size)
    if header is None:
        return None
    frame_type, length = HEADER.unpack(header)
    payload = read_exact(sock, length)
    if payload is None:
        return None
    return frame_type, payload


def write_frame(sock, frame_type, payload=b""):
    sock.sendall(HEADER.pack(frame_type, len(payload)) + payload)


class MicStream:
    """Mic audio of one session: played live, saved as WAV, lost frames counted."""

    def __init__(self):
        os.makedirs(RECORD_DIR, exist_ok=True)
        self.path = os.path.join(RECORD_DIR, time.strftime("%Y%m%d_%H%M%S.wav"))
        self.wav = wave.open(self.path, "wb")
        self.wav.setparams((1, 2, SAMPLE_RATE, 0, "NONE", "NONE"))
        self.player = subprocess.Popen(PLAYER, stdin=subprocess.PIPE, bufsize=0)
        self.frames = 0
        self.lost = 0
        self.next_sequence = None

    def write(self, sequence, pcm):
        if self.next_sequence is not None:
            self.lost += (sequence - self.next_sequence) & 0xFFFF
        self.next_sequence = (sequence + 1) & 0xFFFF
        self.frames += 1
        self.wav.writeframes(pcm)
        self.player.stdin.write(pcm)

    def close(self):
        seconds = self.wav.tell() / SAMPLE_RATE
        self.wav.close()
        self.player.stdin.close()
        self.player.wait()
        print(f"[MIC] {self.frames} frames, {seconds:.1f} s, {self.lost} lost, saved {self.path}", flush=True)


class ChipHandler(socketserver.BaseRequestHandler):
    """One connected chip: each TEXT_IN gets a streamed reply, with the history of its session."""

    def answer(self, history):
        start = time.monotonic()
        first = 0.0
        reply = ""
        system = [{"role": "system", "content": SYSTEM_PROMPT}]
        for piece in chat(system + history):
            first = first or time.monotonic() - start
            reply += piece
            write_frame(self.request, TEXT_OUT, piece.encode())
        write_frame(self.request, DONE)
        print(f"[LLM][TX] {reply!r} first={first:.2f}s total={time.monotonic() - start:.2f}s", flush=True)
        return reply

    def handle(self):
        print(f"[TCP] connected {self.client_address[0]}", flush=True)
        history = []
        self.mic = None
        while True:
            frame = read_frame(self.request)
            if frame is None:
                break
            frame_type, payload = frame
            if frame_type == SESSION_START:
                history.clear()
                print("[SESSION] start", flush=True)
            elif frame_type == SESSION_END:
                print(f"[SESSION] end, {len(history)} messages deleted", flush=True)
                history.clear()
                self.close_mic()
            elif frame_type == AUDIO_UP:
                self.on_audio(payload)
            elif frame_type == TEXT_IN:
                self.on_text(history, payload.decode())
            else:
                print(f"[TCP][DROP] frame type 0x{frame_type:02x}", flush=True)
        self.close_mic()
        print(f"[TCP] closed {self.client_address[0]}", flush=True)

    def on_audio(self, payload):
        if self.mic is None:
            self.mic = MicStream()
        (sequence,) = SEQUENCE.unpack_from(payload)
        self.mic.write(sequence, payload[SEQUENCE.size:])

    def close_mic(self):
        if self.mic is not None:
            self.mic.close()
            self.mic = None

    def on_text(self, history, text):
        print(f"[LLM][RX] {text!r}", flush=True)
        history.append({"role": "user", "content": text})
        history.append({"role": "assistant", "content": self.answer(history)})
        del history[:-HISTORY_MAX]


class AdapterServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


if __name__ == "__main__":
    load_model()
    print(f"[TCP] listening on {LISTEN_ADDR[0]}:{LISTEN_ADDR[1]}, model {MODEL}", flush=True)
    AdapterServer(LISTEN_ADDR, ChipHandler).serve_forever()
