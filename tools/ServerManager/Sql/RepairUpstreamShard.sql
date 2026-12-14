-- OpenVSRO PR #45. Run explicitly against SRO_VT_SHARD.
SET NOCOUNT ON;
SET XACT_ABORT ON;

IF DB_NAME() <> N'SRO_VT_SHARD'
    THROW 51000, 'Select SRO_VT_SHARD before applying this migration.', 1;
IF OBJECT_ID(N'dbo._Items', N'U') IS NULL
    OR OBJECT_ID(N'dbo._RefRentItem', N'U') IS NULL
    THROW 51001, 'The shard database is missing the rental tables.', 1;

DECLARE @ProcedureId int = OBJECT_ID(N'dbo._SMC_EDIT_TRIJOB', N'P');
DECLARE @Definition nvarchar(max) = OBJECT_DEFINITION(@ProcedureId);
DECLARE @Original nvarchar(200) =
    N'SELECT CharID FROM _Char WITH (NOLOCK) WHERE CharName16 = @CharName';
DECLARE @Corrected nvarchar(200) =
    N'SELECT @CharID = CharID FROM _Char WITH (NOLOCK) WHERE CharName16 = @CharName';
DECLARE @CreateHeader nvarchar(100) = N'CREATE PROCEDURE [dbo]._SMC_EDIT_TRIJOB';
DECLARE @HeaderOffset int = CHARINDEX(@CreateHeader, @Definition);
IF @Definition IS NULL
    OR (CHARINDEX(@Original, @Definition) = 0 AND CHARINDEX(@Corrected, @Definition) = 0)
    OR (CHARINDEX(@Original, @Definition) > 0 AND @HeaderOffset = 0)
    THROW 51002, 'The Trijob procedure differs from the supported definition.', 1;

-- Preserve the existing procedure's SET options when altering it.
IF EXISTS (SELECT 1 FROM sys.sql_modules WHERE object_id = @ProcedureId AND uses_ansi_nulls = 0)
    SET ANSI_NULLS OFF;
ELSE
    SET ANSI_NULLS ON;
IF EXISTS (SELECT 1 FROM sys.sql_modules WHERE object_id = @ProcedureId AND uses_quoted_identifier = 0)
    SET QUOTED_IDENTIFIER OFF;
ELSE
    SET QUOTED_IDENTIFIER ON;

BEGIN TRANSACTION;
IF OBJECT_ID(N'dbo._ExistsServiceOffRentItem', N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo._ExistsServiceOffRentItem AS
        IF EXISTS (
            SELECT 1 FROM dbo._Items AS item
            JOIN dbo._RefRentItem AS rental ON rental.RefItemID = item.RefItemID
            WHERE rental.Service = 0
        ) RETURN -1;
        RETURN 0;');

IF CHARINDEX(@Original, @Definition) > 0
BEGIN
    SET @Definition = STUFF(@Definition, @HeaderOffset, LEN(@CreateHeader),
        N'ALTER PROCEDURE [dbo]._SMC_EDIT_TRIJOB');
    SET @Definition = REPLACE(@Definition, @Original, @Corrected);
    EXEC sys.sp_executesql @Definition;
END;
COMMIT;
