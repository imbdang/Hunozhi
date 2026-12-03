"""The LLM: Qwen served by the local Ollama (binary in ./ollama, models in ./models)."""
import json
import urllib.request

OLLAMA_URL = "http://127.0.0.1:11434/api/chat"
MODEL = "qwen3:4b-instruct"
# Sent with every request: Ollama reloads the model when num_ctx changes.
OPTIONS = {"num_ctx": 2048, "num_predict": 128}     # context window, longest reply (tokens)


def ollama_request(body):
    data = json.dumps(body).encode()
    return urllib.request.Request(OLLAMA_URL, data=data, headers={"Content-Type": "application/json"})


def load_model():
    """Load the model into RAM and keep it there, so the first question is not slow."""
    urllib.request.urlopen(ollama_request({"model": MODEL, "keep_alive": -1, "options": OPTIONS})).read()


def chat(messages):
    """Yield the pieces of the reply as Ollama generates them."""
    body = {
        "model": MODEL,
        "messages": messages,
        "stream": True,
        "keep_alive": -1,
        "options": OPTIONS,
    }
    with urllib.request.urlopen(ollama_request(body)) as response:
        for line in response:
            piece = json.loads(line)["message"]["content"]
            if piece:
                yield piece
