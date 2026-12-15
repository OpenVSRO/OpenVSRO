-- SQL-001: _ExistsServiceOffRentItem belongs to the shard database.
-- Joymax's text, byte for byte, as the official vSRO 1.188 package ships it in SRO_VT_ACCOUNT
-- (created 2011-09-18). Run it on the shard database (SRO_VT_SHARD): sqlcmd -d SRO_VT_SHARD -i SQL-001_shard_ExistsServiceOffRentItem.sql
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
DROP PROCEDURE IF EXISTS [dbo].[_ExistsServiceOffRentItem]
GO



CREATE procedure [dbo].[_ExistsServiceOffRentItem]
as

if( exists (select * from _Items with (nolock) where RefItemID in (select RefItemID from _RefRentItem where Service = 0 ) ) )
begin
return -1
end


GO
