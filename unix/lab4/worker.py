import hashlib
import json
import signal
import socket

import pika

from broker import TASK_QUEUE, connect, declare_tasks


def run():
    stopping = False
    worker = socket.gethostname()

    def stop(_signal, _frame):
        nonlocal stopping
        stopping = True

    signal.signal(signal.SIGTERM, stop)
    signal.signal(signal.SIGINT, stop)

    with connect() as connection:
        channel = connection.channel()
        declare_tasks(channel)
        channel.basic_qos(prefetch_count=1)
        print(f"{worker}: ready")

        for method, properties, data in channel.consume(TASK_QUEUE, inactivity_timeout=1):
            if method is not None:
                if properties.reply_to:
                    result = {"sha256": hashlib.sha256(data).hexdigest(), "worker": worker}
                    channel.basic_publish(
                        exchange="",
                        routing_key=properties.reply_to,
                        body=json.dumps(result).encode(),
                        properties=pika.BasicProperties(correlation_id=properties.correlation_id),
                    )
                channel.basic_ack(method.delivery_tag)
            if stopping:
                break


if __name__ == "__main__":
    run()
