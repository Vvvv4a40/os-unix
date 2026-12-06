import os

import pika


TASK_QUEUE = "sha256.tasks"
REPLY_TIMEOUT = 8


def connect():
    params = pika.URLParameters(os.environ["AMQP_URL"])
    params.socket_timeout = 2
    params.stack_timeout = 4
    params.blocked_connection_timeout = 4
    return pika.BlockingConnection(params)


def declare_tasks(channel):
    channel.queue_declare(queue=TASK_QUEUE, durable=True)
