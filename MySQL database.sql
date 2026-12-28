CREATE DATABASE IF NOT EXISTS ev_charging;
USE ev_charging;

-- One row represents one charging session.
-- The required assignment attributes are user, points and datetime_stamp.
CREATE TABLE IF NOT EXISTS charging_records (
    session_id BIGINT AUTO_INCREMENT PRIMARY KEY,
    `user` VARCHAR(100) NOT NULL,
    points INT NOT NULL DEFAULT 0,
    datetime_stamp TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
        ON UPDATE CURRENT_TIMESTAMP,
    status ENUM('ACTIVE', 'COMPLETED') NOT NULL DEFAULT 'ACTIVE',
    started_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    ended_at DATETIME NULL,
    duration_seconds INT NOT NULL DEFAULT 0,
    amount_rm DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    INDEX idx_user (`user`),
    INDEX idx_user_status (`user`, status)
);
