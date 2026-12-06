# UNIX 2. Конкурентный контейнер

## Как работает

Воркеры используют один именованный том `files`, смонтированный в `/shared`.
Каждый воркер один раз получает случайный UUID. Он по очереди создаёт и удаляет
файлы с паузой в одну секунду между операциями. В каждый файл он записывает UUID
и порядковый номер, начиная с `1`.

`flock` блокирует общий служебный файл `.lock`. Под блокировкой скрипт ищет
первое свободное имя (`001`, `002`, …) и создаёт файл. Удаление выполняется
под той же блокировкой, чтобы уже просмотренное имя не освободилось во время
поиска. Паузы и вывод в журнал идут после снятия блокировки.

## Запуск

Из корня репозитория в PowerShell при запущенном Docker Desktop:

```powershell
docker compose -f unix/lab2/compose.yaml up -d --build --scale worker=1
docker compose -f unix/lab2/compose.yaml up -d --scale worker=10
docker compose -f unix/lab2/compose.yaml up -d --scale worker=50
```

Каждая команда `up` устанавливает число экземпляров `worker`. Между запусками
можно выполнить команды проверки для выбранного количества контейнеров.

## Проверка

```powershell
docker compose -f unix/lab2/compose.yaml ps
docker compose -f unix/lab2/compose.yaml logs --tail 4 worker
docker compose -f unix/lab2/compose.yaml exec -T worker flock -s /shared/.lock ls -la /shared
```

В журнале каждого воркера чередуются `created` и `removed`. UUID остаётся тем же,
а порядковый номер растёт. Последняя команда показывает список файлов в томе
под общей блокировкой.

## Завершение

```powershell
docker compose -f unix/lab2/compose.yaml down --volumes
```

При штатной остановке воркер удаляет свой текущий файл. `--volumes` удаляет
учебный том.
