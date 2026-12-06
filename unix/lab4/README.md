# 4. Горизонтально масштабируемый сервис

Сервис считает SHA‑256 тела HTTP-запроса. Python даёт HTTP-сервер и SHA‑256 в стандартной библиотеке, Pika связывает оба приложения с RabbitMQ.

- `api` получает `POST /sha256`, отправляет задачу в общую очередь и ждёт результат в отдельной временной очереди. Идентификатор запроса связывает ответ с задачей.
- `broker` передаёт задачи из общей очереди доступным воркерам. `prefetch_count=1` ограничивает каждого воркера одной неподтверждённой задачей.
- `worker` считает хеш, отправляет ответ и подтверждает задачу. Если воркер оборвётся до подтверждения, брокер сможет передать задачу другой реплике. При штатной остановке воркер завершает взятую задачу и выходит.

Из корня репозитория в PowerShell с запущенным Docker Desktop:

```powershell
docker compose -f unix/lab4/compose.yaml up -d --build --scale worker=3
docker compose -f unix/lab4/compose.yaml ps
1..12 | ForEach-Object {
    Invoke-RestMethod -Uri http://127.0.0.1:8084/sha256 -Method Post -ContentType 'text/plain' -Body 'hello'
} | Group-Object worker | Select-Object Name, Count
```

`--scale worker=3` запускает три одинаковых воркера. `ps` показывает контейнеры, а `Group-Object worker` показывает, сколько ответов пришло от каждой реплики. Для `hello` хеш начинается с `2cf24dba`. Если запросы отправлены сразу после запуска, дождитесь запуска реплик и повторите их. При отсутствии ответа API возвращает HTTP `504`.

Увеличить число воркеров до пяти и повторить запросы:

```powershell
docker compose -f unix/lab4/compose.yaml up -d --scale worker=5
```

Завершить демонстрацию и удалить контейнеры и том учебного брокера:

```powershell
docker compose -f unix/lab4/compose.yaml down -v
```
