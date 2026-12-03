#!/usr/bin/env bash
# Start Ollama (binary and models live in llm/) and the adapter.
#   ./start.sh          Ctrl-C stops both
set -euo pipefail
cd "$(dirname "$0")"

export OLLAMA_MODELS="$PWD/llm/models"
export OLLAMA_HOST=127.0.0.1:11434

./llm/ollama/bin/ollama serve > llm/ollama.log 2>&1 &
trap 'kill $!' EXIT

until ./llm/ollama/bin/ollama list > /dev/null 2>&1; do
    sleep 0.2
done

python3 adapter.py
