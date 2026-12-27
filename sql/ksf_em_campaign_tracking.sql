-- 0_ksf_crm_campaign_tracking
-- Table definition for campaign contact-level tracking.
-- Applied by activate_extension() via update_databases();

CREATE TABLE IF NOT EXISTS `0_ksf_crm_campaign_tracking` (
  `id` INT(11) NOT NULL AUTO_INCREMENT,
  `campaign_id` INT(11) NOT NULL,
  `contact_id` INT(11) DEFAULT NULL,
  `email` VARCHAR(255) NOT NULL,
  `sent_at` DATETIME DEFAULT NULL,
  `opened` TINYINT(1) NOT NULL DEFAULT 0,
  `opened_at` DATETIME DEFAULT NULL,
  `clicked` TINYINT(1) NOT NULL DEFAULT 0,
  `clicked_at` DATETIME DEFAULT NULL,
  `channel` VARCHAR(32) DEFAULT 'email',
  PRIMARY KEY (`id`),
  UNIQUE KEY `idx_campaign_email` (`campaign_id`, `email`),
  KEY `idx_campaign` (`campaign_id`),
  KEY `idx_contact` (`contact_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
