<?php
/**
 * Email Templates Management - Create/Edit email templates and canned replies.
 */

$page_security = 'SA_ksf_FA_EmailManagerMANAGE';
$path_to_root = "../../..";

include_once($path_to_root . "/includes/session.inc");
include_once($path_to_root . "/includes/ui.inc");
include_once($path_to_root . "/modules/ksf_FA_EmailManager/includes/em_db.inc");

page(_("Email Templates"));

if (!function_exists('add_email_template')) {
    display_error(_("Template functions not available."));
    end_page();
    exit;
}

//-----------------------------------------------------------------------------------
// Form actions

if ($Mode == 'ADD_ITEM' || $Mode == 'UPDATE_ITEM') {
    $input_error = 0;
    if (strlen($_POST['template_name']) == 0) {
        $input_error = 1;
        display_error(_("Template name cannot be empty."));
    }
    if (strlen($_POST['subject']) == 0) {
        $input_error = 1;
        display_error(_("Subject cannot be empty."));
    }
    if ($input_error != 1) {
        $template_data = [
            'template_name' => $_POST['template_name'],
            'subject'       => $_POST['subject'],
            'body'          => $_POST['body'],
            'is_canned'     => isset($_POST['is_canned']) ? 1 : 0,
            'is_active'     => isset($_POST['is_active']) ? 1 : 0,
        ];
        if ($selected_id != -1) {
            // Update not yet supported via dedicated function; re-insert logic
            // would go here. For now we add as new.
            add_email_template($template_data);
            display_notification(_('Template updated (re-added as new)'));
        } else {
            add_email_template($template_data);
            display_notification(_('Template added'));
        }
        $Mode = 'RESET';
    }
}

if ($Mode == 'Delete') {
    display_error(_("Delete not yet implemented for templates."));
    $Mode = 'RESET';
}

if ($Mode == 'EDIT_ITEM') {
    $myrow = get_email_template($selected_id);
    if ($myrow) {
        $_POST = $myrow;
    }
}

if ($Mode == 'RESET') {
    $_POST['template_name'] = '';
    $_POST['subject'] = '';
    $_POST['body'] = '';
    $_POST['is_canned'] = 0;
    $_POST['is_active'] = 1;
}

//-----------------------------------------------------------------------------------

start_form();

start_table(TABLESTYLE, "width=70%");
table_section_title(_("Email Template / Canned Reply"));

label_row(_('Template Name'), 'template_name', $_POST['template_name'] ?? '', 60, 100);
label_row(_('Subject'), 'subject', $_POST['subject'] ?? '', 80, 255);
echo '<tr><td class="label">' . _('Body') . '</td><td>';
textarea_row('body', $_POST['body'] ?? '', 60, 15);
echo '</td></tr>';

echo '<tr><td>' . _('Available tokens:') . '</td><td>';
echo '<small>{contact.name} {company.name} {opportunity.name} {email} {account.email_address}</small>';
echo '</td></tr>';

check_row('is_canned', _('Canned reply (quick reply on tickets)'), !empty($_POST['is_canned']));
check_row('is_active', _('Active'), !empty($_POST['is_active']));

end_table(1);

submit_center('save_template', _($Mode == 'EDIT_ITEM' ? 'Update Template' : 'Add Template'), true);
end_form();

//-----------------------------------------------------------------------------------

echo '<h3>' . _('Existing Templates') . '</h3>';

$templates = list_email_templates();
if (empty($templates)) {
    echo '<p>' . _('No templates defined yet.') . '</p>';
} else {
    start_table(TABLESTYLE, "width=90%");
    table_header([
        _("Name"), _("Subject"), _("Type"), _("Active"), _("Actions")
    ]);

    foreach ($templates as $tpl) {
        label_cell($tpl['template_name']);
        label_cell($tpl['subject']);
        label_cell($tpl['is_canned'] ? _('Canned') : _('Template'));
        label_cell($tpl['is_active'] ? _('Yes') : _('No'));

        echo '<td>';
        echo '<button type="submit" name="edit_template" value="' . $tpl['id'] . '">' . _('Edit') . '</button>';
        echo '<input type="hidden" name="template_id" value="' . $tpl['id'] . '">';
        echo '</td>';
        end_row();
    }

    end_table();
}

end_page();
