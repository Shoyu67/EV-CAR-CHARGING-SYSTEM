
<?php
// ==========================================
// DATABASE CONNECTION
// ==========================================

$host = "mysql";
$dbname = "ev_charging";
$username = "root";
$password = "root123";

try {
    $pdo = new PDO(
        "mysql:host=$host;dbname=$dbname;charset=utf8mb4",
        $username,
        $password
    );

    $pdo->setAttribute(PDO::ATTR_ERRMODE, PDO::ERRMODE_EXCEPTION);

    // ==========================================
    // DASHBOARD SUMMARY
    // ==========================================

    $active = $pdo->query(
        "SELECT COUNT(*) FROM charging_records
         WHERE status = 'ACTIVE'"
    )->fetchColumn();

    $completed = $pdo->query(
        "SELECT COUNT(*) FROM charging_records
         WHERE status = 'COMPLETED'"
    )->fetchColumn();

    $revenue = $pdo->query(
        "SELECT COALESCE(SUM(amount_rm), 0)
         FROM charging_records
         WHERE status = 'COMPLETED'"
    )->fetchColumn();

    $points = $pdo->query(
        "SELECT COALESCE(SUM(points), 0)
         FROM charging_records"
    )->fetchColumn();

    // ==========================================
    // ACTIVE CHARGING SESSIONS
    // ==========================================

    $activeSessions = $pdo->query(
        "SELECT session_id, user, duration_seconds,
                amount_rm, points
         FROM charging_records
         WHERE status = 'ACTIVE'
         ORDER BY started_at DESC"
    )->fetchAll(PDO::FETCH_ASSOC);

    // ==========================================
    // RECENT CHARGING HISTORY
    // ==========================================

    $history = $pdo->query(
        "SELECT session_id, user, duration_seconds,
                amount_rm, points, ended_at
         FROM charging_records
         WHERE status = 'COMPLETED'
         ORDER BY ended_at DESC
         LIMIT 5"
    )->fetchAll(PDO::FETCH_ASSOC);

} catch (PDOException $e) {
    die("Database connection failed. Please check the database service.");
}

// ==========================================
// FORMAT CHARGING DURATION
// ==========================================

function formatDuration($seconds) {
    $minutes = floor($seconds / 60);
    $remainingSeconds = $seconds % 60;

    return sprintf("%02d:%02d", $minutes, $remainingSeconds);
}
?>

<!DOCTYPE html>
<html lang="en">

<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <meta http-equiv="refresh" content="5">

    <title>EV Charging | Admin Dashboard</title>

    <style>

        /* ======================================
           GENERAL STYLING
        ====================================== */

        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }

        body {
            font-family: Arial, sans-serif;
            background: #111827;
            color: #f9fafb;
            padding: 35px 5%;
        }

        .container {
            max-width: 1400px;
            margin: auto;
        }

        /* ======================================
           HEADER
        ====================================== */

        .header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 35px;
            flex-wrap: wrap;
            gap: 15px;
        }

        .logo {
            font-size: 14px;
            font-weight: bold;
            letter-spacing: 2px;
            color: #34d399;
            margin-bottom: 10px;
        }

        .header h1 {
            font-size: 28px;
            margin-bottom: 8px;
        }

        .subtitle {
            color: #9ca3af;
            font-size: 13px;
        }

        .system-status {
            background: #064e3b;
            color: #6ee7b7;
            padding: 10px 16px;
            border-radius: 20px;
            font-size: 12px;
            font-weight: bold;
        }

        /* ======================================
           SECTION TITLES
        ====================================== */

        .section-title {
            font-size: 19px;
            margin-bottom: 18px;
            color: #ffffff;
        }

        /* ======================================
           SUMMARY CARDS
        ====================================== */

        .summary-grid {
            display: grid;
            grid-template-columns: repeat(4, 1fr);
            gap: 18px;
            margin-bottom: 35px;
        }

        .summary-card {
            background: #1f2937;
            border: 1px solid #374151;
            border-radius: 12px;
            padding: 23px;
            transition: 0.2s;
        }

        .summary-card:hover {
            border-color: #34d399;
            transform: translateY(-3px);
        }

        .card-label {
            color: #9ca3af;
            font-size: 13px;
            margin-bottom: 15px;
        }

        .card-value {
            color: #34d399;
            font-size: 28px;
            font-weight: bold;
        }

        /* ======================================
           TABLE CONTAINER
        ====================================== */

        .table-container {
            background: #1f2937;
            border: 1px solid #374151;
            border-radius: 12px;
            overflow-x: auto;
            margin-bottom: 35px;
        }

        table {
            width: 100%;
            border-collapse: collapse;
            min-width: 650px;
        }

        th {
            background: #273548;
            color: #9ca3af;
            font-size: 12px;
            text-align: left;
            padding: 17px;
            font-weight: 600;
        }

        td {
            padding: 17px;
            border-top: 1px solid #374151;
            color: #e5e7eb;
            font-size: 13px;
        }

        tbody tr:hover {
            background: #273548;
        }

        /* ======================================
           STATUS LABELS
        ====================================== */

        .status-active {
            display: inline-block;
            background: #064e3b;
            color: #6ee7b7;
            padding: 6px 12px;
            border-radius: 20px;
            font-size: 11px;
            font-weight: bold;
        }

        .status-completed {
            display: inline-block;
            background: #1e3a5f;
            color: #93c5fd;
            padding: 6px 12px;
            border-radius: 20px;
            font-size: 11px;
            font-weight: bold;
        }

        .amount {
            color: #34d399;
            font-weight: bold;
        }

        /* ======================================
           EMPTY TABLE MESSAGE
        ====================================== */

        .empty-message {
            text-align: center;
            color: #9ca3af;
            padding: 25px;
        }

        /* ======================================
           FOOTER
        ====================================== */

        .footer {
            text-align: center;
            color: #6b7280;
            font-size: 12px;
            padding: 20px;
            border-top: 1px solid #374151;
        }

        /* ======================================
           RESPONSIVE DESIGN
        ====================================== */

        @media (max-width: 900px) {
            .summary-grid {
                grid-template-columns: repeat(2, 1fr);
            }
        }

        @media (max-width: 500px) {
            body {
                padding: 20px;
            }

            .summary-grid {
                grid-template-columns: 1fr;
            }

            .header h1 {
                font-size: 23px;
            }
        }

    </style>
</head>

<body>

<div class="container">

    <!-- ======================================
         DASHBOARD HEADER
    ====================================== -->

    <div class="header">

        <div>
            <div class="logo">⚡ EV CHARGING SYSTEM</div>

            <h1>Admin Dashboard</h1>

            <p class="subtitle">
                Monitor and manage charging activities
            </p>
        </div>

        <div class="system-status">
            ● SYSTEM ONLINE
        </div>

    </div>


    <!-- ======================================
         DASHBOARD OVERVIEW
    ====================================== -->

    <h2 class="section-title">Dashboard Overview</h2>

    <div class="summary-grid">

        <div class="summary-card">
            <p class="card-label">Active Sessions</p>
            <p class="card-value">
                <?= number_format($active) ?>
            </p>
        </div>

        <div class="summary-card">
            <p class="card-label">Completed Sessions</p>
            <p class="card-value">
                <?= number_format($completed) ?>
            </p>
        </div>

        <div class="summary-card">
            <p class="card-label">Total Revenue</p>
            <p class="card-value">
                RM <?= number_format((float)$revenue, 2) ?>
            </p>
        </div>

        <div class="summary-card">
            <p class="card-label">Total Points</p>
            <p class="card-value">
                <?= number_format((float)$points, 2) ?>
            </p>
        </div>

    </div>


    <!-- ======================================
         ACTIVE CHARGING SESSIONS
    ====================================== -->

    <h2 class="section-title">Active Charging Sessions</h2>

    <div class="table-container">

        <table>

            <thead>
                <tr>
                    <th>Session ID</th>
                    <th>Username</th>
                    <th>Duration</th>
                    <th>Amount (RM)</th>
                    <th>Points</th>
                    <th>Status</th>
                </tr>
            </thead>

            <tbody>

                <?php if (!empty($activeSessions)): ?>

                    <?php foreach ($activeSessions as $session): ?>

                        <tr>
                            <td>
                                #<?= htmlspecialchars($session['session_id']) ?>
                            </td>

                            <td>
                                <?= htmlspecialchars($session['user']) ?>
                            </td>

                            <td>
                                <?= formatDuration((int)$session['duration_seconds']) ?>
                            </td>

                            <td class="amount">
                                <?= number_format((float)$session['amount_rm'], 2) ?>
                            </td>

                            <td>
                                <?= number_format((float)$session['points'], 2) ?>
                            </td>

                            <td>
                                <span class="status-active">ACTIVE</span>
                            </td>
                        </tr>

                    <?php endforeach; ?>

                <?php else: ?>

                    <tr>
                        <td colspan="6" class="empty-message">
                            No active charging sessions at the moment.
                        </td>
                    </tr>

                <?php endif; ?>

            </tbody>

        </table>

    </div>


    <!-- ======================================
         RECENT CHARGING HISTORY
    ====================================== -->

    <h2 class="section-title">Recent Charging History</h2>

    <div class="table-container">

        <table>

            <thead>
                <tr>
                    <th>Session ID</th>
                    <th>Username</th>
                    <th>Duration</th>
                    <th>Amount (RM)</th>
                    <th>Points</th>
                    <th>Status</th>
                </tr>
            </thead>

            <tbody>

                <?php if (!empty($history)): ?>

                    <?php foreach ($history as $session): ?>

                        <tr>
                            <td>
                                #<?= htmlspecialchars($session['session_id']) ?>
                            </td>

                            <td>
                                <?= htmlspecialchars($session['user']) ?>
                            </td>

                            <td>
                                <?= formatDuration((int)$session['duration_seconds']) ?>
                            </td>

                            <td class="amount">
                                <?= number_format((float)$session['amount_rm'], 2) ?>
                            </td>

                            <td>
                                <?= number_format((float)$session['points'], 2) ?>
                            </td>

                            <td>
                                <span class="status-completed">COMPLETED</span>
                            </td>
                        </tr>

                    <?php endforeach; ?>

                <?php else: ?>

                    <tr>
                        <td colspan="6" class="empty-message">
                            No completed charging sessions yet.
                        </td>
                    </tr>

                <?php endif; ?>

            </tbody>

        </table>

    </div>


    <!-- ======================================
         FOOTER
    ====================================== -->

    <div class="footer">
        EV Charging Management System
        <br><br>
        Dashboard automatically refreshes every 5 seconds.
    </div>

</div>

</body>
</html>
