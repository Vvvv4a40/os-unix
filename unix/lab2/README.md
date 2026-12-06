# UNIX 2. Конкурентный контейнер

Из корня репозитория в PowerShell при запущенном Docker Desktop:

```powershell
docker compose -f unix/lab2/compose.yaml up -d --build --scale worker=1
docker compose -f unix/lab2/compose.yaml up -d --scale worker=10
docker compose -f unix/lab2/compose.yaml up -d --scale worker=50
docker compose -f unix/lab2/compose.yaml ps
docker compose -f unix/lab2/compose.yaml logs --tail 4 worker
```

Каждая команда `up` устанавливает число экземпляров `worker`. Все экземпляры
монтируют один именованный том `files` в `/shared`. Скрипт один раз получает
случайный UUID, а затем записывает в каждый файл этот UUID и номер файла для
данного экземпляра, начиная с `1`.

Снимок содержимого тома под блокировкой:

```powershell
docker compose -f unix/lab2/compose.yaml exec -T worker flock -s /shared/.lock ls -la /shared
```

`flock` блокирует общий служебный файл `.lock`. Под блокировкой скрипт ищет
первое свободное имя (`001`, `002`, …) и создаёт файл. Удаление выполняется
под той же блокировкой, чтобы уже просмотренное имя не освободилось во время
поиска. Паузы по одной секунде и вывод в журнал идут после снятия блокировки.

Остановить контейнеры можно через `docker compose -f unix/lab2/compose.yaml down`.
При штатной остановке воркер удаляет свой текущий файл. Параметр `--volumes`
у команды `down` дополнительно удаляет общий том этой лабы.
