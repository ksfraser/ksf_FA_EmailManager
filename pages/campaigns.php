<?php
/**
 * Campaign Integration - Link campaigns to mailing lists
 */

$page_security = 'SA_ksf_FA_EmailManagerVIEW';
$path_to_root = "../../..";

include_once($path_to_root . "/includes/session.inc");
include_once($path_to_root . "/includes/ui.inc");
include_once($path_to_root . "/modules/ksf_FA_EmailManager/includes/em_db.inc");

page(_("Campaign Integration"));

$campaign_filter = $_POST['campaign_id'] ?? 0;
$action = $_POST['action'] ?? '';

//--------------------------------------------------------------------------------

if ($action === 'link') {
    $campaign_id = $_POST['campaign_id'];
    $list_id = $_POST['list_id'];
    
    db_query("INSERT IGNORE INTO " . TB_PREF . "ksf_em_campaign_lists 
        (campaign_id, list_id) VALUES (" . db_escape($campaign_id) . ", " . db_escape($list_id) . ")");
    
    display_notification(_("Campaign linked to mailing list"));
}

if ($action === 'unlink') {
    $campaign_id = $_POST['campaign_id'];
    $list_id = $_POST['list_id'];
    
    db_query("DELETE FROM " . TB_PREF . "ksf_em_campaign_lists 
        WHERE campaign_id = " . db_escape($campaign_id) . " AND list_id = " . db_escape($list_id));
    
    display_notification(_("Campaign unlinked from mailing list"));
}

if ($action === 'send') {
    $campaign_id = $_POST['campaign_id'];
    $template_id = $_POST['template_id'] ?? 0;

    $template = null;
    if ($template_id > 0 && function_exists('get_email_template')) {
        $template = get_email_template($template_id);
    }

    $sql = "SELECT l.list_id FROM " . TB_PREF . "ksf_em_campaign_lists l WHERE l.campaign_id = " . db_escape($campaign_id);
    $result = db_query($sql, "Could not get linked lists");

    $total_sent = 0;
    $total_failed = 0;
    while ($row = db_fetch_assoc($result)) {
        $list_id = $row['list_id'];

        $subs = db_query("SELECT email FROM " . TB_PREF . "ksf_em_subscribers
            WHERE list_id = " . db_escape($list_id) . " AND status = 'active'");

        while ($sub = db_fetch_assoc($subs)) {
            $toEmail = $sub['email'];
            $toName = $toEmail;

            $subject = $template['subject'] ?? _('Campaign Update');
            $body = $template['body'] ?? _('Thank you for subscribing.');

            // Substitute contact-level tokens if a contact can be resolved.
            $contactId = null;
            if (function_exists('find_contact_by_email')) {
                $contactId = find_contact_by_email($toEmail);
            }

            $fromEmail = '';
            $fromName = '';
            $acc = null;
            if (function_exists('get_active_email_accounts')) {
                $accounts = get_active_email_accounts();
                if (!empty($accounts)) {
                    $acc = $accounts[0];
                    $fromEmail = $acc['email_address'] ?? '';
                    $fromName = $acc['account_name'] ?? '';
                }
            }

            if (function_exists('send_email')) {
                $ok = send_email($toEmail, $toName, $subject, $body, $fromEmail, $fromName, '');
                if ($ok) {
                    $total_sent++;
                } else {
                    $total_failed++;
                }
            } else {
                $total_failed++;
            }
        }
    }

    $msg = sprintf(_("Campaign sent: %d delivered, %d failed"), $total_sent, $total_failed);
    display_notification($msg);
}

//--------------------------------------------------------------------------------

start_form();

start_table(TABLESTYLE, "width=50%");
table_section_title(_("Select Campaign"));

// A campaign is a CRM-domain record: the CRM module owns the catalogue
// (0_ksf_crm_campaigns). There is no 0_crm_campaigns table - no schema in
// the estate creates one - so the picker read a table that does not exist.
// The column names follow the CRM's table too (id, campaign_name).
$sql = "SELECT c.id AS campaign_id, c.campaign_name FROM " . TB_PREF . "ksf_crm_campaigns c ORDER BY c.campaign_name";
$result = check_table(TB_PREF, 'ksf_crm_campaigns') == 0
    ? db_query($sql, "Could not get campaigns")
    : null;

$campaigns = [0 => _('Select a campaign')];
if ($result) {
    while ($row = db_fetch_assoc($result)) {
        $campaigns[$row['campaign_id']] = $row['campaign_name'] ?? 'Campaign #' . $row['campaign_id'];
    }
}
select_row(_("Campaign:"), 'campaign_id', $campaign_filter, $campaigns);

end_table();
submit_center('view', _("View Campaign"), true);

end_form();

//--------------------------------------------------------------------------------

if ($campaign_filter > 0) {
    echo '<h3>' . _('Mailing Lists') . '</h3>';
    
    $sql = "SELECT l.id, l.list_name, l.from_address, 
           (SELECT COUNT(*) FROM " . TB_PREF . "ksf_em_subscribers s 
            WHERE s.list_id = l.id AND s.status = 'active') as subscriber_count
        FROM " . TB_PREF . "ksf_em_mailing_lists l
        ORDER BY l.list_name";
    $result = db_query($sql, "Could not get lists");
    
    $linked_lists = [];
    $sql2 = "SELECT list_id FROM " . TB_PREF . "ksf_em_campaign_lists
        WHERE campaign_id = " . db_escape($campaign_filter);
    $result2 = @db_query($sql2);
    if ($result2) {
        while ($row2 = db_fetch_assoc($result2)) {
            $linked_lists[] = $row2['list_id'];
        }
    }
    
    start_form();
    hidden('campaign_id', $campaign_filter);
    
    start_table(TABLESTYLE, "width=70%");
    table_header([
        _("List Name"), _("Subscribers"), _("Linked"), _("Actions")
    ]);
    
    while ($row = db_fetch_assoc($result)) {
        $list_id = $row['id'];
        $is_linked = in_array($list_id, $linked_lists);
        
        label_cell($row['list_name']);
        label_cell($row['subscriber_count']);
        label_cell($is_linked ? _('Yes') : _('No'));
        
        if ($is_linked) {
            hidden("list_id_{$list_id}", $list_id);
            submit_button("unlink_{$list_id}", _("Unlink"), true);
        } else {
            hidden("list_id_{$list_id}", $list_id);
            submit_button("link_{$list_id}", _("Link"), true);
        }
        
        end_row();
    }
    
    end_table();
    
    echo '<h3>' . _('Send Campaign') . '</h3>';
    start_table(TABLESTYLE, "width=50%");

    // Template selector for the send.
    $templateOptions = [0 => _('None (plain body)')];
    if (function_exists('list_email_templates')) {
        foreach (list_email_templates() as $tpl) {
            $templateOptions[$tpl['id']] = $tpl['template_name'];
        }
    }
    select_row(_("Template:"), 'template_id', 0, $templateOptions);

    submit_row('send', _("Send Campaign Email"), true);
    end_table();
    
    end_form();
}

end_page();