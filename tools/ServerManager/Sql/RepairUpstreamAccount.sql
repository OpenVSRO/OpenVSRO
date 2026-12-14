-- OpenVSRO PR #45. Run explicitly against SRO_VT_ACCOUNT.
SET NOCOUNT ON;
SET XACT_ABORT ON;

IF DB_NAME() <> N'SRO_VT_ACCOUNT'
    THROW 51000, 'Select SRO_VT_ACCOUNT before applying this migration.', 1;
IF OBJECT_ID(N'dbo._WriteOutResetPlayTime', N'U') IS NULL
    OR OBJECT_ID(N'dbo.TB_User', N'U') IS NULL
    THROW 51001, 'The account database is missing the required tables.', 1;

BEGIN TRANSACTION;
IF NOT EXISTS (SELECT 1 FROM dbo._WriteOutResetPlayTime WITH (UPDLOCK, HOLDLOCK))
    INSERT dbo._WriteOutResetPlayTime (LatestResetTime) VALUES (1);

IF OBJECT_ID(N'dbo.sr_member1') IS NULL
    EXEC(N'CREATE VIEW dbo.sr_member1 AS
        SELECT JID AS sr_code, StrUserID AS sr_id FROM dbo.TB_User;');
COMMIT;
