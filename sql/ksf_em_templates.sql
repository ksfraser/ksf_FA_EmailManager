-- 0_ksf_em_templates
-- Table definition + pre-seed data for ksf_em_templates.
-- Applied by activate_extension() via update_databases();
-- the FA install engine replaces 0_ with TB_PREF.

-- Email templates + canned replies for BR-CRM-02 (Email Integration).
-- Tokens use {token} syntax resolved via the contact/opportunity/lead DTO.

CREATE TABLE IF NOT EXISTS `0_ksf_em_templates` (
  `id` INT(11) NOT NULL AUTO_INCREMENT,
  `template_name` VARCHAR(100) NOT NULL,
  `subject` VARCHAR(255) NOT NULL,
  `body` TEXT NOT NULL,
  `is_canned` TINYINT(1) NOT NULL DEFAULT 0,
  `is_active` TINYINT(1) NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_is_canned` (`is_canned`),
  KEY `idx_is_active` (`is_active`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- Pre-seed a default canned reply.
INSERT IGNORE INTO `0_ksf_em_templates`
  (`template_name`, `subject`, `body`, `is_canned`, `is_active`)
VALUES
  ('Acknowledgement', 'Re: {subject}', 'Dear {contact.name},\n\nThank you for your email. We have received your message and will respond shortly.\n\nBest regards,\n{account.email_address}', 1, 1);
