#!/usr/bin/env bash

set -euo pipefail

if [[ $EUID -ne 0 ]]; then
    echo "Запустите установщик с правами root"
    exit 1
fi

PROJECT_DIR="$(cd -- "$(dirname -- "$0")" && pwd)"

SERVICE_NAME="hp-journal"
SERVICE_USER="hp_agent"
SERVICE_DIR="/var/lib/hp-journal"
SERVICE_FILE="/etc/systemd/system/hp-journal.service"
BINARY="/usr/local/libexec/hp-journal"

# Проверка исходных файлов

for file in \
    include/DataBase.h \
    include/SSHserver.h \
    src/DataBase.cpp \
    src/SSHserver.cpp \
    src/main.cpp
do
    if [[ ! -f "$PROJECT_DIR/$file" ]]; then
        echo "Не найден файл $file"
        exit 1
    fi
done

# Подключение к PostgreSQL от имени администратора БД

dbadmin()
{
    runuser -u postgres -- psql -X -w -v ON_ERROR_STOP=1 \
        -h /var/run/postgresql -p 5432 -d honeypot "$@"
}

cd /

echo "Проверка базы данных"

ready=$(dbadmin -Atc "
    SELECT current_setting('server_version_num')::int >= 160000
    AND to_regclass('hp.attempts') IS NOT NULL
    AND EXISTS (
        SELECT 1 FROM pg_roles
        WHERE rolname = 'hp_writer'
        AND NOT rolcanlogin
        AND NOT rolsuper
    );
")

if [[ "$ready" != "t" ]]; then
    echo "Проверьте PostgreSQL, таблицу hp.attempts и роль hp_writer"
    exit 1
fi

# Проверка существующей установки

MARKER="$SERVICE_DIR/.hp-managed"

if [[ ! -f "$MARKER" ]]; then

    if getent passwd "$SERVICE_USER" >/dev/null ||
       getent group "$SERVICE_USER" >/dev/null; then
        echo "Системная учётная запись hp_agent уже существует"
        exit 1
    fi

    if [[ -e "$SERVICE_FILE" || -e "$BINARY" || -e "$SERVICE_DIR" ]]; then
        echo "Обнаружена существующая установка"
        exit 1
    fi

    role=$(dbadmin -Atc "SELECT 1 FROM pg_roles WHERE rolname = 'hp_agent';")

    if [[ -n "$role" ]]; then
        echo "Роль hp_agent уже существует"
        exit 1
    fi

else
    if [[ "$(cat "$MARKER")" != "hp-journal-v1" ]]; then
        echo "Неизвестная версия установки"
        exit 1
    fi
fi

# Проверка порта

if ! systemctl is-active --quiet "$SERVICE_NAME"; then

    if [[ -n "$(ss -H -ltn 'sport = :22')" ]]; then
        echo "Порт 22 уже занят"
        exit 1
    fi
fi

# Установка необходимых библиотек

echo "Установка зависимостей"

apt-get update

apt-get install -y --no-install-recommends \
    g++ \
    pkg-config \
    libssh-dev \
    libpqxx-dev \
    libpq-dev \
    openssh-client

# Сборка серверного приложения

echo "Сборка приложения"

BUILD_DIR=$(mktemp -d)

trap 'rm -rf -- "$BUILD_DIR"' EXIT

EXTRA_FLAGS=()

if [[ "$(pkg-config --modversion libpqxx)" == "7.10.0" ]]; then

    echo '{ local: _ZN4pqxx9type_name*; _ZGVN4pqxx9type_name*; };' \
        > "$BUILD_DIR/pqxx-local.map"

    EXTRA_FLAGS+=("-Wl,--version-script=$BUILD_DIR/pqxx-local.map")
fi

g++ -std=c++17 -O2 -Wall -Wextra -pthread \
    -I"$PROJECT_DIR/include" \
    "$PROJECT_DIR/src/main.cpp" \
    "$PROJECT_DIR/src/DataBase.cpp" \
    "$PROJECT_DIR/src/SSHserver.cpp" \
    "${EXTRA_FLAGS[@]}" \
    $(pkg-config --cflags --libs libssh libpqxx libpq) \
    -o "$BUILD_DIR/hp-journal"

# Создание рабочего каталога

if [[ ! -f "$MARKER" ]]; then

    install -d -o root -g root -m 0750 "$SERVICE_DIR"

    echo "hp-journal-v1" > "$MARKER"

fi

# Создание системной учётной записи

if ! getent passwd "$SERVICE_USER" >/dev/null; then

    useradd --system --user-group \
        --no-create-home \
        --home-dir "$SERVICE_DIR" \
        --shell /usr/sbin/nologin \
        "$SERVICE_USER"

fi

if [[ "$(id -gn hp_agent)" != "hp_agent" ||
      "$(getent passwd hp_agent | cut -d: -f6-7)" != "$SERVICE_DIR:/usr/sbin/nologin" ]]; then
    echo "Неожиданные параметры системной учётной записи"
    exit 1
fi

install -d -o root -g hp_agent -m 0750 "$SERVICE_DIR"
install -d -o root -g hp_agent -m 0750 "$SERVICE_DIR/Key"

# Создание роли PostgreSQL

echo "Настройка прав PostgreSQL"

dbadmin <<'SQL'

BEGIN;

DO $setup$
BEGIN

    IF NOT EXISTS (
        SELECT 1 FROM pg_roles WHERE rolname = 'hp_agent'
    ) THEN

        CREATE ROLE hp_agent
            LOGIN
            INHERIT
            NOSUPERUSER
            NOCREATEDB
            NOCREATEROLE
            NOREPLICATION
            NOBYPASSRLS
            PASSWORD NULL;

        COMMENT ON ROLE hp_agent IS 'hp-journal-v1';

    ELSIF NOT EXISTS (
        SELECT 1 FROM pg_roles
        WHERE rolname = 'hp_agent'
        AND shobj_description(oid, 'pg_authid') = 'hp-journal-v1'
        AND rolcanlogin
        AND NOT rolsuper
        AND NOT rolcreatedb
        AND NOT rolcreaterole
        AND NOT rolreplication
        AND NOT rolbypassrls
    ) THEN

        RAISE EXCEPTION 'Проверьте роль hp_agent';

    END IF;

END;
$setup$;

GRANT hp_writer TO hp_agent WITH INHERIT TRUE;
GRANT hp_writer TO hp_agent WITH SET FALSE;

COMMIT;

SQL

# Создание отдельного ключа службы

KEY="$SERVICE_DIR/Key/ssh_host_ed25519_key"

if [[ ! -e "$KEY" ]]; then

    ssh-keygen -q -t ed25519 -N '' -C hp-journal -f "$KEY"

fi

if [[ ! -f "$KEY" || -L "$KEY" ]]; then
    echo "Ошибка проверки ключа службы"
    exit 1
fi

chown root:hp_agent "$KEY"
chmod 0640 "$KEY"

# Установка исполняемого файла

if [[ ! -d /usr/local/libexec ]]; then
    install -d -m 0755 /usr/local/libexec
fi

install -m 0755 "$BUILD_DIR/hp-journal" "$BINARY.new"

# Проверка подключения к базе данных

echo "Проверка подключения к PostgreSQL"

if ! runuser -u hp_agent -- "$BINARY.new" --check-db; then

    rm -f -- "$BINARY.new"

    echo "Ошибка подключения к PostgreSQL"
    echo "Проверьте локальную peer-аутентификацию и права hp_writer"

    exit 1
fi

# Создание службы systemd

cat > "$BUILD_DIR/hp-journal.service" <<'UNIT'
[Unit]
Description=SSH Honeypot - журнал событий
After=network.target postgresql.service
Wants=postgresql.service

[Service]
Type=exec

User=hp_agent
Group=hp_agent

WorkingDirectory=/var/lib/hp-journal

Environment=HP_BIND_ADDRESS=0.0.0.0

ExecStart=/usr/local/libexec/hp-journal

Restart=on-failure
RestartSec=10s

UMask=0077
LimitCORE=0

NoNewPrivileges=true
PrivateTmp=true
PrivateDevices=true
ProtectHome=true
ProtectSystem=strict
ProtectKernelTunables=true
ProtectKernelModules=true
ProtectControlGroups=true
RestrictSUIDSGID=true
RestrictAddressFamilies=AF_UNIX AF_INET AF_INET6
CapabilityBoundingSet=CAP_NET_BIND_SERVICE
AmbientCapabilities=CAP_NET_BIND_SERVICE

[Install]
WantedBy=multi-user.target
UNIT

mv -f -- "$BINARY.new" "$BINARY"

install -m 0644 "$BUILD_DIR/hp-journal.service" "$SERVICE_FILE"

# Настройка автозапуска

systemctl daemon-reload
systemctl enable "$SERVICE_NAME"
systemctl restart "$SERVICE_NAME"

sleep 1

if systemctl is-active --quiet "$SERVICE_NAME"; then

    echo "Служба успешно запущена"

    ss -ltn 'sport = :22'

else

    echo "Ошибка запуска службы"

    journalctl -u "$SERVICE_NAME" -n 20 --no-pager

    exit 1
fi