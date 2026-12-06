FROM debian:13-slim

RUN command -v flock
WORKDIR /shared
COPY worker.sh /usr/local/bin/worker.sh
CMD ["/bin/sh", "/usr/local/bin/worker.sh"]
