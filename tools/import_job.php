<?php

declare(strict_types=1);

/**
 * CLI entry point for scheduled email import (BR-COM-04 / BR-CRM-02).
 *
 * Syncs every active email account with auto_import enabled whose
 * import_frequency has elapsed since last_import. Intended to be run from
 * cron, e.g.:
 *
 *   * * * * * php /var/www/html/modules/ksf_FA_EmailManager/tools/import_job.php >> /var/log/ksf_email_import.log 2>&1
 *
 * Boots FA's DB connection directly (config_db.php + mysqli + FA-shaped
 * db_* wrappers) so it runs standalone without a web request.
 *
 * PHP 7.3 compatible.
 *
 * @package KsfFA_EmailManager
 * @since 1.0.0
 */

$path_to_root = dirname(__DIR__, 3);
if (!is_file($path_to_root . '/config_db.php')) {
    fwrite(STDERR, "FA config_db.php not found at $path_to_root\n");
    exit(2);
}

require_once $path_to_root . '/config_db.php';

if (!isset($db_connections[0])) {
    fwrite(STDERR, "BOOT FAIL: no db_connections\n");
    exit(2);
}

$connInfo = $db_connections[0];
$db = new mysqli(
    $connInfo['host'],
    $connInfo['dbuser'],
    $connInfo['dbpassword'],
    $connInfo['dbname'],
    $connInfo['port'] ?? 3306
);
if ($db->connect_errno) {
    fwrite(STDERR, "CONNECT FAIL: " . $db->connect_error . "\n");
    exit(2);
}
$db->query("SET sql_mode = ''");

if (!defined('TB_PREF')) {
    define('TB_PREF', $connInfo['tbpref'] ?? '0_');
}

/** FA-shaped procedural wrappers over the live handle. */
function db_query($sql, $err_msg = null)
{
    global $db;
    $result = $db->query($sql);
    if ($result === false && $err_msg !== null) {
        fwrite(STDERR, "DB ERROR: $err_msg [" . $db->error . "] [$sql]\n");
    }
    return $result;
}

function db_escape($value)
{
    global $db;
    if ($value === null) {
        return 'NULL';
    }
    return "'" . $db->real_escape_string((string) $value) . "'";
}

function db_fetch_assoc($result)
{
    if ($result === false || $result === true) {
        return false;
    }
    return $result ? $result->fetch_assoc() : false;
}

function db_num_rows($result)
{
    if ($result === false || $result === true) {
        return 0;
    }
    return $result->num_rows;
}

function db_insert_id()
{
    global $db;
    return (int) $db->insert_id;
}

$_SESSION['language'] = (object) array('encoding' => 'UTF-8', 'code' => 'en_US');
$_SESSION['wa_current_user'] = (object) array('cur_con' => 0);

require_once $path_to_root . '/modules/ksf_FA_EmailManager/includes/em_db.inc';
require_once $path_to_root . '/modules/ksf_FA_EmailManager/includes/em_routing.inc';

$accounts = get_active_email_accounts();
$syncedTotal = 0;
$now = new DateTimeImmutable();

foreach ($accounts as $account) {
    if (empty($account['auto_import'])) {
        continue;
    }

    $frequency = (int) ($account['import_frequency'] ?? 60);
    if ($frequency <= 0) {
        $frequency = 60;
    }

    $lastImport = $account['last_import'] ?? null;
    $due = true;
    if ($lastImport !== null && $lastImport !== '') {
        $last = new DateTimeImmutable($lastImport);
        $due = $now >= $last->modify('+' . $frequency . ' minutes');
    }

    if (!$due) {
        continue;
    }

    $result = sync_email_account((int) $account['id']);
    if (isset($result['error'])) {
        fwrite(STDERR, "Account {$account['id']} ({$account['email_address']}): " . $result['error'] . "\n");
    } else {
        $syncedTotal += (int) ($result['count'] ?? 0);
        fwrite(STDOUT, "Account {$account['id']} ({$account['email_address']}): synced " . (int) ($result['count'] ?? 0) . " emails\n");
    }
}

fwrite(STDOUT, sprintf("%s total_synced=%d\n", $now->format('Y-m-d H:i:s'), $syncedTotal));
exit(0);
