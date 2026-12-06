import json
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from time import monotonic
from uuid import uuid4

import pika

from broker import REPLY_TIMEOUT, TASK_QUEUE, connect, declare_tasks


def request_hash(data):
    response = None
    correlation_id = str(uuid4())

    def receive(_channel, _method, properties, body):
        nonlocal response
        if properties.correlation_id == correlation_id:
            response = body

    with connect() as connection:
        channel = connection.channel()
        declare_tasks(channel)
        reply_queue = channel.queue_declare(queue="", exclusive=True).method.queue
        channel.basic_consume(reply_queue, receive, auto_ack=True)
        channel.basic_publish(
            exchange="",
            routing_key=TASK_QUEUE,
            body=data,
            properties=pika.BasicProperties(
                reply_to=reply_queue,
                correlation_id=correlation_id,
                expiration=str(REPLY_TIMEOUT * 1000),
            ),
        )

        deadline = monotonic() + REPLY_TIMEOUT
        while response is None:
            remaining = deadline - monotonic()
            if remaining <= 0:
                raise TimeoutError
            connection.process_data_events(time_limit=min(remaining, 0.1))
        return response


class ApiHandler(BaseHTTPRequestHandler):
    def reply(self, status, body):
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def error(self, status, message):
        self.reply(status, json.dumps({"error": message}).encode())

    def do_POST(self):
        if self.path != "/sha256":
            self.error(404, "Use POST /sha256")
            return
        try:
            size = int(self.headers.get("Content-Length", "-1"))
        except ValueError:
            size = -1
        if size < 0:
            self.error(400, "A valid Content-Length is required")
            return
        if size > 65536:
            self.error(413, "Body must be at most 64 KiB")
            return

        self.connection.settimeout(4)
        try:
            data = self.rfile.read(size)
        except TimeoutError:
            self.error(408, "Request body timed out")
            return
        if len(data) != size:
            self.error(400, "Incomplete request body")
            return

        try:
            response = request_hash(data)
        except TimeoutError:
            self.error(504, "No worker replied in time")
        except (pika.exceptions.AMQPError, OSError) as exc:
            self.log_error("AMQP request failed: %s", type(exc).__name__)
            self.error(503, "Broker unavailable")
        else:
            self.reply(200, response)


if __name__ == "__main__":
    ThreadingHTTPServer(("0.0.0.0", 8080), ApiHandler).serve_forever()
