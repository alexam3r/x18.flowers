-- x18.flowers: схема телеметрии для MySQL 8.0+ / MariaDB 10.6+.
--
-- Выполнить в базе, к которой подключается Node-RED (например, `USE flowers;`).
-- Время хранится в московском времени (+03:00): так его видно в сырой
-- таблице. Москва не переходит на летнее время, поэтому фиксированное
-- смещение безопасно. EVENT очистки использует то же смещение.
-- VIEW flowers_status_local дополнительно отдаёт created_at_utc.
--
-- МИГРАЦИЯ с предыдущей версии таблицы (если таблица flowers_status уже есть,
-- но без колонок reset_reason, rssi, sunset_mode, nightlight_mode, active_effect):
--
--   ALTER TABLE flowers_status
--     ADD COLUMN reset_reason    VARCHAR(16) NOT NULL DEFAULT 'UNKNOWN' AFTER uptime_s,
--     ADD COLUMN rssi            SMALLINT    NOT NULL DEFAULT 0         AFTER reset_reason,
--     ADD COLUMN sunset_mode     VARCHAR(16) NOT NULL DEFAULT 'OFF'     AFTER sunrise_mode,
--     ADD COLUMN nightlight_mode VARCHAR(16) NOT NULL DEFAULT 'OFF'     AFTER sunset_mode,
--     ADD COLUMN active_effect   VARCHAR(16) NOT NULL DEFAULT 'none'    AFTER nightlight_mode;
--
-- Затем выполните блок CREATE OR REPLACE VIEW и блок EVENT ниже.
--
-- Очистка старых записей выполняется EVENT-ом, а не DELETE в каждом INSERT:
-- один DELETE на каждую телеметрию (раз в 10 с) создаёт лишнюю нагрузку и
-- конкурирует с вставками. EVENT раз в час делает то же самое дешевле и
-- продолжает работать, даже если Node-RED временно остановлен.

CREATE TABLE IF NOT EXISTS flowers_status (
  id              BIGINT UNSIGNED  NOT NULL AUTO_INCREMENT,
  created_at      DATETIME(3)      NOT NULL COMMENT 'Europe/Moscow (+03:00), время замера',
  free_ram        INT UNSIGNED     NOT NULL COMMENT 'ESP.getFreeHeap(), байт',
  uptime_s        BIGINT UNSIGNED  NOT NULL COMMENT 'uptime (64-bit), секунды',
  reset_reason    VARCHAR(16)      NOT NULL DEFAULT 'UNKNOWN' COMMENT 'POWERON/SW/BROWNOUT/PWR_GLITCH/USB/...',
  rssi            SMALLINT         NOT NULL DEFAULT 0 COMMENT 'Wi-Fi RSSI, dBm',
  sunrise_mode    VARCHAR(16)      NOT NULL DEFAULT 'OFF' COMMENT 'OFF / ACTIVE',
  sunset_mode     VARCHAR(16)      NOT NULL DEFAULT 'OFF' COMMENT 'OFF / ACTIVE',
  nightlight_mode VARCHAR(16)      NOT NULL DEFAULT 'OFF' COMMENT 'OFF / ACTIVE',
  active_effect   VARCHAR(16)      NOT NULL DEFAULT 'none' COMMENT 'none/breathing/clouds/shimmer/candle/storm/glitch',
  fade_s          DECIMAL(4,2)     NOT NULL COMMENT 'fadeTime, секунды',
  int_s           DECIMAL(4,2)     NOT NULL COMMENT 'interval каскада, секунды',
  brightness      TINYINT UNSIGNED NOT NULL COMMENT 'глобальная яркость, %',
  p1_on           TINYINT(1)       NOT NULL COMMENT '1 = ON, 0 = OFF',
  p1_brightness   TINYINT UNSIGNED NOT NULL COMMENT 'яркость полки 1, %',
  p2_on           TINYINT(1)       NOT NULL COMMENT '1 = ON, 0 = OFF',
  p2_brightness   TINYINT UNSIGNED NOT NULL COMMENT 'яркость полки 2, %',
  p3_on           TINYINT(1)       NOT NULL COMMENT '1 = ON, 0 = OFF',
  p3_brightness   TINYINT UNSIGNED NOT NULL COMMENT 'яркость полки 3, %',
  p4_on           TINYINT(1)       NOT NULL COMMENT '1 = ON, 0 = OFF',
  p4_brightness   TINYINT UNSIGNED NOT NULL COMMENT 'яркость полки 4, %',
  p5_on           TINYINT(1)       NOT NULL COMMENT '1 = ON, 0 = OFF',
  p5_brightness   TINYINT UNSIGNED NOT NULL COMMENT 'яркость полки 5, %',
  PRIMARY KEY (id),
  KEY idx_created_at (created_at)
) ENGINE=InnoDB
  DEFAULT CHARSET=utf8mb4
  COLLATE=utf8mb4_unicode_ci
  COMMENT='Телеметрия x18.flowers, хранение 72 часа';

-- created_at в таблице — московское время. Представление оставляет его как
-- created_at_local и добавляет created_at_utc. CONVERT_TZ с числовыми
-- смещениями работает без загруженных timezone-таблиц MySQL.
CREATE OR REPLACE VIEW flowers_status_local AS
SELECT
  id,
  created_at AS created_at_local,
  CONVERT_TZ(created_at, '+03:00', '+00:00') AS created_at_utc,
  free_ram,
  uptime_s,
  reset_reason,
  rssi,
  sunrise_mode,
  sunset_mode,
  nightlight_mode,
  active_effect,
  fade_s,
  int_s,
  brightness,
  p1_on,
  p1_brightness,
  p2_on,
  p2_brightness,
  p3_on,
  p3_brightness,
  p4_on,
  p4_brightness,
  p5_on,
  p5_brightness
FROM flowers_status;

-- Проверить планировщик событий:
--   SHOW VARIABLES LIKE 'event_scheduler';
-- Если OFF, включить (нужны права SUPER / SYSTEM_VARIABLES_ADMIN):
--   SET GLOBAL event_scheduler = ON;
-- Для постоянного включения после перезапуска сервера добавить в my.cnf:
--   [mysqld]
--   event_scheduler=ON

-- DROP + CREATE, а не CREATE EVENT IF NOT EXISTS: IF NOT EXISTS не обновляет
-- тело уже существующего EVENT.
DROP EVENT IF EXISTS ev_flowers_status_cleanup;

CREATE EVENT ev_flowers_status_cleanup
  ON SCHEDULE EVERY 1 HOUR
  COMMENT 'Удаляет телеметрию x18.flowers старше 72 часов'
  DO
    DELETE FROM flowers_status
    WHERE created_at < DATE_SUB(
      DATE_ADD(UTC_TIMESTAMP(3), INTERVAL 3 HOUR),
      INTERVAL 72 HOUR
    );

-- Полезные проверки после импорта:
--   SELECT COUNT(*) FROM flowers_status;
--   SELECT * FROM flowers_status_local ORDER BY id DESC LIMIT 10;
--   SHOW CREATE EVENT ev_flowers_status_cleanup;
