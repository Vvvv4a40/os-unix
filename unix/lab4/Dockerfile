FROM python:3.13-slim AS base
WORKDIR /app
COPY requirements.txt ./
RUN pip install --no-cache-dir -r requirements.txt
COPY broker.py ./

FROM base AS api
COPY api.py ./
CMD ["python", "-u", "api.py"]

FROM base AS worker
COPY worker.py ./
CMD ["python", "-u", "worker.py"]
