<?php
/**
 * Email Manager Database Functions
 */

// Try to load event manager
@include_once __DIR__ . '/../../vendor/ksfraser/event/src/Ksfraser/Event/EventManager.php';
$use_events = class_exists('Ksfraser\Event\EventManager');

function em_dispatch_event(string $eventName, $eventData = null): void
{
    if ($use_events && class_exists('Ksfraser\Event\EventManager')) {
        try {
            \Ksfraser\Event\EventManager::dispatchEvent($eventName, $eventData);
        } catch (Exception $e) {
            error_log('EM Event Error: ' . $e->getMessage());
        }
    }
    if (function_exists('add_hook')) {
        add_hook($eventName, function($data) use ($eventData) { return $eventData; });
    }
}

function add_email_account($account_data)
{
    $sql = "INSERT INTO " . TB_PREF . "ksf_em_accounts
        (account_name, email_address, account_type, server_host, server_port, encryption,
         username, password, sync_folder, is_active, debtor_no, contact_id,
         auto_import, import_frequency)
    VALUES (" . db_escape($account_data['account_name']) . ",
            " . db_escape($account_data['email_address']) . ",
            " . db_escape($account_data['account_type']) . ",
            " . db_escape($account_data['server_host']) . ",
            " . db_escape($account_data['server_port']) . ",
            " . db_escape($account_data['encryption']) . ",
            " . db_escape($account_data['username']) . ",
            " . db_escape($account_data['password']) . ",
            " . db_escape($account_data['sync_folder']) . ",
            " . db_escape($account_data['is_active']) . ",
            " . db_escape($account_data['debtor_no']) . ",
            " . db_escape($account_data['contact_id']) . ",
            " . db_escape($account_data['auto_import'] ?? 0) . ",
            " . db_escape($account_data['import_frequency'] ?? 60) . ")";

    db_query($sql, "Could not add email account");
    return db_insert_id();
}

function get_email_account($account_id)
{
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_accounts WHERE id = " . db_escape($account_id);
    $result = db_query($sql, "Could not get email account");
    return db_fetch_assoc($result);
}

function get_active_email_accounts()
{
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_accounts WHERE is_active = 1";
    $result = db_query($sql, "Could not get email accounts");
    $accounts = [];
    while ($row = db_fetch_assoc($result)) {
        $accounts[] = $row;
    }
    return $accounts;
}

function update_email_account($account_id, $account_data)
{
    $sql = "UPDATE " . TB_PREF . "ksf_em_accounts SET
        account_name = " . db_escape($account_data['account_name']) . ",
        email_address = " . db_escape($account_data['email_address']) . ",
        server_host = " . db_escape($account_data['server_host']) . ",
        server_port = " . db_escape($account_data['server_port']) . ",
        encryption = " . db_escape($account_data['encryption']) . ",
        username = " . db_escape($account_data['username']) . ",
        password = " . db_escape($account_data['password']) . ",
        sync_folder = " . db_escape($account_data['sync_folder']) . ",
        is_active = " . db_escape($account_data['is_active']) . ",
        debtor_no = " . db_escape($account_data['debtor_no']) . ",
        contact_id = " . db_escape($account_data['contact_id']) . ",
        auto_import = " . db_escape($account_data['auto_import'] ?? 0) . ",
        import_frequency = " . db_escape($account_data['import_frequency'] ?? 60) . "
    WHERE id = " . db_escape($account_id);

    db_query($sql, "Could not update email account");
}

function delete_email_account($account_id)
{
    $sql = "DELETE FROM " . TB_PREF . "ksf_em_accounts WHERE id = " . db_escape($account_id);
    db_query($sql, "Could not delete email account");
}

function get_email_accounts()
{
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_accounts ORDER BY account_name";
    $result = db_query($sql, "Could not get accounts");
    $accounts = [];
    while ($row = db_fetch_assoc($result)) {
        $accounts[] = $row;
    }
    return $accounts;
}

function save_inbound_email($email_data)
{
    $sql = "INSERT INTO " . TB_PREF . "ksf_em_inbound_emails
        (message_id, subject, from_address, from_name, to_address, cc_addresses, bcc_addresses,
         body_text, body_html, attachments, received_date, raw_headers, routing_action,
         linked_entity_id, linked_entity_type, debtor_no, contact_id, account_id)
    VALUES (" . db_escape($email_data['message_id']) . ",
            " . db_escape($email_data['subject']) . ",
            " . db_escape($email_data['from_address']) . ",
            " . db_escape($email_data['from_name']) . ",
            " . db_escape($email_data['to_address']) . ",
            " . db_escape($email_data['cc_addresses']) . ",
            " . db_escape($email_data['bcc_addresses']) . ",
            " . db_escape($email_data['body_text']) . ",
            " . db_escape($email_data['body_html']) . ",
            " . db_escape($email_data['attachments']) . ",
            " . db_escape($email_data['received_date']) . ",
            " . db_escape($email_data['raw_headers']) . ",
            " . db_escape($email_data['routing_action']) . ",
            " . db_escape($email_data['linked_entity_id']) . ",
            " . db_escape($email_data['linked_entity_type']) . ",
            " . db_escape($email_data['debtor_no']) . ",
            " . db_escape($email_data['contact_id']) . ",
            " . db_escape($email_data['account_id']) . ")";

    db_query($sql, "Could not save inbound email");
    $email_id = db_insert_id();
    
    em_dispatch_event('email_received', ['email_id' => $email_id, 'data' => $email_data]);
    
    return $email_id;
}

function get_inbound_email($email_id)
{
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_inbound_emails WHERE id = " . db_escape($email_id);
    $result = db_query($sql, "Could not get inbound email");
    return db_fetch_assoc($result);
}

function get_unprocessed_emails($limit = 50)
{
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_inbound_emails 
        WHERE is_processed = 0 
        ORDER BY received_date ASC 
        LIMIT " . db_escape($limit);
    $result = db_query($sql, "Could not get unprocessed emails");
    $emails = [];
    while ($row = db_fetch_assoc($result)) {
        $emails[] = $row;
    }
    return $emails;
}

function mark_email_processed($email_id)
{
    $sql = "UPDATE " . TB_PREF . "ksf_em_inbound_emails SET is_processed = 1 WHERE id = " . db_escape($email_id);
    db_query($sql, "Could not mark email processed");
}

function add_mailing_list($list_data)
{
    $sql = "INSERT INTO " . TB_PREF . "ksf_em_mailing_lists
        (list_name, description, from_address, from_name, reply_to, subscription_type, is_active)
    VALUES (" . db_escape($list_data['list_name']) . ",
            " . db_escape($list_data['description']) . ",
            " . db_escape($list_data['from_address']) . ",
            " . db_escape($list_data['from_name']) . ",
            " . db_escape($list_data['reply_to']) . ",
            " . db_escape($list_data['subscription_type']) . ",
            " . db_escape($list_data['is_active']) . ")";

    db_query($sql, "Could not add mailing list");
    return db_insert_id();
}

function get_mailing_list($list_id)
{
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_mailing_lists WHERE id = " . db_escape($list_id);
    $result = db_query($sql, "Could not get mailing list");
    return db_fetch_assoc($result);
}

function add_subscriber($subscriber_data)
{
    $subscribe_token = bin2hex(random_bytes(16));
    $unsubscribe_token = bin2hex(random_bytes(16));
    
    $sql = "INSERT INTO " . TB_PREF . "ksf_em_subscribers
        (list_id, email, name, debtor_no, contact_id, status, subscribe_token, unsubscribe_token)
    VALUES (" . db_escape($subscriber_data['list_id']) . ",
            " . db_escape($subscriber_data['email']) . ",
            " . db_escape($subscriber_data['name']) . ",
            " . db_escape($subscriber_data['debtor_no']) . ",
            " . db_escape($subscriber_data['contact_id']) . ",
            " . db_escape($subscriber_data['status'] ?? 'pending') . ",
            " . db_escape($subscribe_token) . ",
            " . db_escape($unsubscribe_token) . ")";

    db_query($sql, "Could not add subscriber");
    $subscriber_id = db_insert_id();
    
    em_dispatch_event('mailinglist.subscribed', [
        'subscriber_id' => $subscriber_id,
        'list_id' => $subscriber_data['list_id'],
        'email' => $subscriber_data['email'],
    ]);
    
    return $subscriber_id;
}

function get_subscribers($list_id)
{
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_subscribers WHERE list_id = " . db_escape($list_id);
    $result = db_query($sql, "Could not get subscribers");
    $subscribers = [];
    while ($row = db_fetch_assoc($result)) {
        $subscribers[] = $row;
    }
    return $subscribers;
}

function confirm_subscriber($subscribe_token)
{
    $sql = "UPDATE " . TB_PREF . "ksf_em_subscribers SET status = 'active' 
        WHERE subscribe_token = " . db_escape($subscribe_token);
    db_query($sql, "Could not confirm subscriber");
}

function unsubscribe_by_token($unsubscribe_token)
{
    $sql = "UPDATE " . TB_PREF . "ksf_em_subscribers SET status = 'unsubscribed' 
        WHERE unsubscribe_token = " . db_escape($unsubscribe_token);
    db_query($sql, "Could not unsubscribe");
}

/**
 * Resolve a debtor_no from an email address.
 *
 * 0_debtors_master has no `email` column (stock FA 2.4.3: 16 columns, verified
 * live) and no module adds one, so the debtor cannot be looked up directly.
 * FA's native model is inverted instead: the address lives on 0_crm_persons,
 * and 0_crm_contacts is the person -> entity xref whose entity_id is the
 * debtor_no when type = 'customer'. That is the exact pairing FA itself writes
 * via add_crm_contact('customer', 'general', $debtor_no, $person_id) at
 * sales/manage/customers.php, so person -> contact -> debtor is the FA-native
 * resolution. Filtering on type also stops a cust_branch/supplier row (whose
 * entity_id is a branch or supplier number, not a debtor_no) being returned.
 *
 * @param string $email_address From-address to resolve.
 *
 * @return string|null debtor_no, or null when there is no match. A person
 *                     that exists but has no customer contact returns null,
 *                     as does an empty or unknown address.
 */
function find_debtor_by_email($email_address)
{
    if (!is_string($email_address)) return null;

    $email_address = trim($email_address);

    // An empty address would otherwise match a person row whose email column
    // is blank and resolve to that person's debtor.
    if ($email_address === '') return null;

    $sql = "SELECT c.entity_id FROM " . TB_PREF . "crm_contacts c
        INNER JOIN " . TB_PREF . "crm_persons p ON p.id = c.person_id
        WHERE c.type = 'customer'
        AND p.email = " . db_escape($email_address) . "
        AND p.inactive = 0
        ORDER BY c.id ASC LIMIT 1";
    $result = db_query($sql, "Could not find debtor");
    $row = db_fetch_assoc($result);

    if (!$row || $row['entity_id'] === null || $row['entity_id'] === '') {
        return null;
    }

    return $row['entity_id'];
}

function find_contact_by_email($email_address)
{
    // Native FA model: crm_contacts is a person->entity xref (id, person_id,
    // type, action, entity_id) and carries no email column. The address lives
    // on crm_persons, so the lookup has to join.
    $sql = "SELECT c.id FROM " . TB_PREF . "crm_contacts c
        INNER JOIN " . TB_PREF . "crm_persons p ON p.id = c.person_id
        WHERE p.email = " . db_escape($email_address) . "
        AND p.inactive = 0 LIMIT 1";
    $result = db_query($sql, "Could not find contact");
    $row = db_fetch_assoc($result);
    return $row ? $row['id'] : null;
}

function em_find_customer_match($email_address): array
{
    $debtor_no = find_debtor_by_email($email_address);
    $contact_id = find_contact_by_email($email_address);
    
    return [
        'debtor_no' => $debtor_no,
        'contact_id' => $contact_id,
    ];
}

function route_email($email_id)
{
    $email = get_inbound_email($email_id);
    if (!$email) return null;
    
    $to_address = strtolower($email['to_address']);
    $subject = strtolower($email['subject']);
    $body = strtolower($email['body_text'] ?? '');
    
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_routes 
        WHERE is_active = 1 ORDER BY priority DESC";
    $result = db_query($sql, "Could not get routes");
    
    while ($route = db_fetch_assoc($result)) {
        $route_to = strtolower($route['to_address']);
        
        if (strpos($to_address, $route_to) !== false) {
            $keywords = array_filter(array_map('trim', explode(',', $route['keywords'])));
            
            if (empty($keywords)) {
                return [
                    'action' => $route['action'],
                    'reason' => 'TO match',
                ];
            }
            
            foreach ($keywords as $keyword) {
                if (strpos($subject, $keyword) !== false || strpos($body, $keyword) !== false) {
                    return [
                        'action' => $route['action'],
                        'reason' => "Keyword: $keyword",
                    ];
                }
            }
        }
    }
    
    return ['action' => 'ticket', 'reason' => 'default'];
}

/**
 * Add an email template / canned reply.
 *
 * @param array $data {template_name, subject, body, is_canned, is_active}
 * @return int New template id
 */
function add_email_template($data)
{
    $sql = "INSERT INTO " . TB_PREF . "ksf_em_templates
        (template_name, subject, body, is_canned, is_active)
    VALUES (" . db_escape($data['template_name']) . ",
            " . db_escape($data['subject']) . ",
            " . db_escape($data['body']) . ",
            " . db_escape($data['is_canned'] ?? 0) . ",
            " . db_escape($data['is_active'] ?? 1) . ")";
    db_query($sql, "Could not add email template");
    return db_insert_id();
}

/**
 * Get a single template by id.
 *
 * @param int $id Template id
 * @return array|null
 */
function get_email_template($id)
{
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_templates WHERE id = " . db_escape($id);
    $result = db_query($sql, "Could not get email template");
    return db_fetch_assoc($result);
}

/**
 * List templates, optionally filtered to canned replies only.
 *
 * @param bool $canned_only When true, return only canned replies
 * @return array
 */
function list_email_templates($canned_only = false)
{
    $sql = "SELECT * FROM " . TB_PREF . "ksf_em_templates WHERE is_active = 1";
    if ($canned_only) {
        $sql .= " AND is_canned = 1";
    }
    $sql .= " ORDER BY template_name";
    $result = db_query($sql, "Could not list email templates");
    $out = [];
    while ($row = db_fetch_assoc($result)) {
        $out[] = $row;
    }
    return $out;
}

/**
 * Render a template by substituting {token} placeholders from a data array.
 *
 * Unknown tokens are left literal (never throw).
 *
 * @param string $templateBody Raw template body
 * @param array $data Token => value pairs
 * @return string Rendered body
 */
function render_email_template($templateBody, array $data = [])
{
    $body = $templateBody;
    foreach ($data as $token => $value) {
        $body = str_replace('{' . $token . '}', (string) $value, $body);
    }
    return $body;
}

/**
 * Send an email via the ksf_FA_Mail mailer service and record it as an
 * outbound communication.
 *
 * @param string $toEmail
 * @param string $toName
 * @param string $subject
 * @param string $body
 * @param string $fromEmail
 * @param string $fromName
 * @param string $accountType
 * @return bool True if accepted for delivery
 */
function send_email($toEmail, $toName, $subject, $body, $fromEmail, $fromName = '', $accountType = '')
{
    if (!function_exists('ksf_mail_send')) {
        $mailPath = dirname(__DIR__, 2) . '/ksf_FA_Mail/includes/mail_service.inc';
        if (file_exists($mailPath)) {
            require_once $mailPath;
        }
    }

    $result = false;
    if (function_exists('ksf_mail_send')) {
        $result = ksf_mail_send($toEmail, $toName, $subject, $body, $fromEmail, $fromName, $accountType);
    }

    // Record outbound communication regardless of delivery result for audit.
    $commData = [
        'direction'      => 'OUT',
        'type'           => 'email',
        'subject'        => $subject,
        'body'           => $body,
        'from_address'   => $fromEmail,
        'from_name'      => $fromName,
        'to_address'     => $toEmail,
        'to_name'        => $toName,
        'status'         => $result ? 'sent' : 'failed',
        'sent_at'        => date('Y-m-d H:i:s'),
        'account_type'   => $accountType,
    ];
    if (function_exists('add_communication')) {
        add_communication($commData);
    }

    // Record campaign tracking if a campaign context is present.
    $campaignId = isset($_POST['campaign_id']) ? (int) $_POST['campaign_id'] : 0;
    if ($campaignId > 0 && function_exists('record_campaign_send')) {
        record_campaign_send($campaignId, $toEmail, $toName);
    }

    return $result;
}

/**
 * Record a campaign send for a contact email.
 *
 * @param int $campaignId
 * @param string $email
 * @param string $name
 * @return void
 */
function record_campaign_send(int $campaignId, string $email, string $name = ''): void
{
    $sql = "INSERT IGNORE INTO " . TB_PREF . "ksf_em_campaign_tracking
        (campaign_id, email, sent_at, channel)
        VALUES (" . (int) $campaignId . ", " . db_escape($email) . ", NOW(), 'email')";
    db_query($sql, "Cannot record campaign send");
}

/**
 * Mark a campaign send as opened.
 *
 * @param int $campaignId
 * @param string $email
 * @return void
 */
function record_campaign_open(int $campaignId, string $email): void
{
    $sql = "UPDATE " . TB_PREF . "ksf_em_campaign_tracking
        SET opened = 1, opened_at = NOW()
        WHERE campaign_id = " . (int) $campaignId . " AND email = " . db_escape($email);
    db_query($sql, "Cannot record campaign open");
}

/**
 * Mark a campaign send as clicked.
 *
 * @param int $campaignId
 * @param string $email
 * @return void
 */
function record_campaign_click(int $campaignId, string $email): void
{
    $sql = "UPDATE " . TB_PREF . "ksf_em_campaign_tracking
        SET clicked = 1, clicked_at = NOW()
        WHERE campaign_id = " . (int) $campaignId . " AND email = " . db_escape($email);
    db_query($sql, "Cannot record campaign click");
}

/**
 * Get campaign tracking summary.
 *
 * @param int $campaignId
 * @return array
 */
function get_campaign_tracking(int $campaignId): array
{
    $sql = "SELECT COUNT(*) AS total,
                   SUM(opened) AS opened,
                   SUM(clicked) AS clicked
            FROM " . TB_PREF . "ksf_em_campaign_tracking
            WHERE campaign_id = " . (int) $campaignId;
    $result = db_query($sql, "Cannot get campaign tracking");
    $row = db_fetch_assoc($result);
    return [
        'total'  => (int) ($row['total'] ?? 0),
        'opened' => (int) ($row['opened'] ?? 0),
        'clicked' => (int) ($row['clicked'] ?? 0),
    ];
}
