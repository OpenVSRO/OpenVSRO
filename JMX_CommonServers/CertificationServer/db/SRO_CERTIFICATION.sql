-- SRO_CERTIFICATION database script (schema + seed data).

-- Generated from a stock vSRO certification database dump; server

-- specific values (machine IPs, DB connection strings) are

-- placeholders: edit ServerMachine / Division / Shard rows and the

-- Server.cfg of every module for your own machine name and address.

-- Run with:  sqlcmd -S .\SQLEXPRESS -E -b -i SRO_CERTIFICATION.sql

IF DB_ID(N'SRO_CERTIFICATION') IS NULL

BEGIN

    CREATE DATABASE [SRO_CERTIFICATION];

END

GO

USE [SRO_CERTIFICATION];

GO



CREATE TABLE [dbo].[Content](

	[nID] [tinyint] NOT NULL,

	[szName] [varchar](64) NOT NULL,

 CONSTRAINT [PK__Content__3214EC2719B8A7C8] PRIMARY KEY CLUSTERED 

(

	[nID] ASC

)WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, ALLOW_PAGE_LOCKS = ON, OPTIMIZE_FOR_SEQUENTIAL_KEY = OFF) ON [PRIMARY]

) ON [PRIMARY]

GO

/****** Object:  Table [dbo].[Division]    Script Date: 11/17/2026 7:44:18 AM ******/

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

CREATE TABLE [dbo].[Division](

	[nID] [tinyint] NOT NULL,

	[szName] [varchar](32) NOT NULL,

	[szDBConfig] [varchar](256) NULL,

 CONSTRAINT [PK__Division__3214EC271A898B6D] PRIMARY KEY CLUSTERED 

(

	[nID] ASC

)WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, ALLOW_PAGE_LOCKS = ON, OPTIMIZE_FOR_SEQUENTIAL_KEY = OFF) ON [PRIMARY]

) ON [PRIMARY]

GO

/****** Object:  Table [dbo].[Farm]    Script Date: 11/17/2026 7:44:18 AM ******/

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

CREATE TABLE [dbo].[Farm](

	[nID] [tinyint] NOT NULL,

	[nDivisionID] [tinyint] NOT NULL,

	[szName] [varchar](32) NOT NULL,

	[szDBConfig] [varchar](256) NULL,

 CONSTRAINT [PK__Farm__3214EC278DCA4064] PRIMARY KEY CLUSTERED 

(

	[nID] ASC

)WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, ALLOW_PAGE_LOCKS = ON, OPTIMIZE_FOR_SEQUENTIAL_KEY = OFF) ON [PRIMARY]

) ON [PRIMARY]

GO

/****** Object:  Table [dbo].[FarmContent]    Script Date: 11/17/2026 7:44:18 AM ******/

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

CREATE TABLE [dbo].[FarmContent](

	[nID] [int] IDENTITY(1,1) NOT NULL,

	[nFarmID] [tinyint] NOT NULL,

	[nContentID] [tinyint] NOT NULL,

 CONSTRAINT [PK__FarmContent] PRIMARY KEY CLUSTERED 

(

	[nID] ASC

)WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, ALLOW_PAGE_LOCKS = ON, OPTIMIZE_FOR_SEQUENTIAL_KEY = OFF) ON [PRIMARY]

) ON [PRIMARY]

GO

/****** Object:  Table [dbo].[Module]    Script Date: 11/17/2026 7:44:18 AM ******/

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

CREATE TABLE [dbo].[Module](

	[nID] [tinyint] NOT NULL,

	[szName] [varchar](64) NOT NULL,

PRIMARY KEY CLUSTERED 

(

	[nID] ASC

)WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, ALLOW_PAGE_LOCKS = ON, OPTIMIZE_FOR_SEQUENTIAL_KEY = OFF) ON [PRIMARY]

) ON [PRIMARY]

GO

/****** Object:  Table [dbo].[ServerBody]    Script Date: 11/17/2026 7:44:18 AM ******/

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

CREATE TABLE [dbo].[ServerBody](

	[nID] [smallint] NOT NULL,

	[Service] [tinyint] NOT NULL,

	[nDivisionID] [tinyint] NULL,

	[nFarmID] [tinyint] NULL,

	[nShardID] [smallint] NULL,

	[nMachineID] [int] NOT NULL,

	[nModuleID] [tinyint] NOT NULL,

	[nModuleType] [tinyint] NOT NULL,

	[nCertifierID] [smallint] NULL,

	[nListenerPort] [smallint] NOT NULL,

 CONSTRAINT [PK__F3rre] PRIMARY KEY CLUSTERED 

(

	[nID] ASC

)WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, ALLOW_PAGE_LOCKS = ON, OPTIMIZE_FOR_SEQUENTIAL_KEY = OFF) ON [PRIMARY]

) ON [PRIMARY]

GO

/****** Object:  Table [dbo].[ServerCord]    Script Date: 11/17/2026 7:44:18 AM ******/

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

CREATE TABLE [dbo].[ServerCord](

	[nID] [int] NOT NULL,

	[Service] [tinyint] NOT NULL,

	[nOutletID] [smallint] NOT NULL,

	[nInletID] [smallint] NOT NULL,

	[nBindType] [tinyint] NOT NULL,

 CONSTRAINT [PK__ServerCo__3214EC278202D17A] PRIMARY KEY CLUSTERED 

(

	[nID] ASC

)WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, ALLOW_PAGE_LOCKS = ON, OPTIMIZE_FOR_SEQUENTIAL_KEY = OFF) ON [PRIMARY]

) ON [PRIMARY]

GO

/****** Object:  Table [dbo].[ServerMachine]    Script Date: 11/17/2026 7:44:18 AM ******/

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

CREATE TABLE [dbo].[ServerMachine](

	[nID] [int] NOT NULL,

	[nDivisionID] [tinyint] NULL,

	[szName] [varchar](32) NOT NULL,

	[szPublicIP] [varchar](16) NOT NULL,

	[szPrivateIP] [varchar](16) NOT NULL,

 CONSTRAINT [PK__ServerMa__3214EC276F13B687] PRIMARY KEY CLUSTERED 

(

	[nID] ASC

)WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, ALLOW_PAGE_LOCKS = ON, OPTIMIZE_FOR_SEQUENTIAL_KEY = OFF) ON [PRIMARY]

) ON [PRIMARY]

GO

/****** Object:  Table [dbo].[Shard]    Script Date: 11/17/2026 7:44:18 AM ******/

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

CREATE TABLE [dbo].[Shard](

	[nID] [smallint] NOT NULL,

	[nFarmID] [tinyint] NOT NULL,

	[nContentID] [tinyint] NOT NULL,

	[szName] [varchar](32) NOT NULL,

	[szDBConfig] [varchar](256) NULL,

	[szLogDBConfig] [varchar](256) NULL,

	[nMaxUser] [smallint] NOT NULL,

	[nShardManagerID] [smallint] NULL,

 CONSTRAINT [PK__Shard__3214EC270B93CBD2] PRIMARY KEY CLUSTERED 

(

	[nID] ASC

)WITH (PAD_INDEX = OFF, STATISTICS_NORECOMPUTE = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS = ON, ALLOW_PAGE_LOCKS = ON, OPTIMIZE_FOR_SEQUENTIAL_KEY = OFF) ON [PRIMARY]

) ON [PRIMARY]

GO



INSERT [dbo].[ServerMachine] ([nID], [nDivisionID], [szName], [szPublicIP], [szPrivateIP]) VALUES (1, 22, N'Machine 1', N'127.0.0.1', N'127.0.0.1')

GO



INSERT [dbo].[Content] ([nID], [szName]) VALUES (0, N'DUMMY')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (1, N'Silkroad_Dev')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (2, N'Silkroad_Korea_Yahoo_Official')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (3, N'Silkroad_Korea_Yahoo_Test_IN')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (4, N'SRO_China_Official')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (5, N'SRO_China_TestLocal')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (6, N'Silkroad_Joymax')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (7, N'JoymaxMessenger')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (8, N'ServiceManager')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (9, N'SRO_China_TestIn')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (10, N'SRO_Taiwan_TestIn')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (11, N'SRO_Taiwan_TestLocal')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (12, N'SRO_Taiwan_Official')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (13, N'SRO_DEEPDARK')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (14, N'SRO_Taiwan_BillingTest')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (15, N'SRO_Japan_Official')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (16, N'SRO_Japan_TestLocal')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (17, N'SRO_Japan_TestIn')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (18, N'SRO_Global_TestBed')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (19, N'SRO_Global_TestBed_In')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (20, N'SRO_EuropeTest')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (21, N'SRO_Vietnam_TestIn')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (22, N'SRO_Vietnam_TestLocal')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (23, N'SRO_Net2E_Official')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (24, N'Yahoo_Official_Test')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (25, N'SRO_GNGWC_TestIn')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (26, N'SRO_GNGWC_Official')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (27, N'SRO_China_OpenTest')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (29, N'SRO_GNGWC_Official_Final')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (30, N'CPRJ_Dev')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (31, N'SRO_INTERNAL_EU')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (32, N'SRO_INTERNAL_EU_QUEST')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (33, N'Vietnam_Dev')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (34, N'SRO_China_EuroTest')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (35, N'SRO_Taiwan_FOS CB')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (36, N'SRO_GameOn_Official_Test')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (37, N'SRO_Thailand_TestLocal')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (38, N'SRO_Thailand_Official')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (39, N'SRO_Russia_TestLocal')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (40, N'SRO_Russia_Official')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (41, N'SRO_Japan_TestOTP')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (42, N'SRO_Global_TestBed_OT')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (43, N'SRO_Japan_CGI_TestIn')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (44, N'SRO_Japan_TestLocal_We')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (45, N'SRO_R_JP_TestLocal_We')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (46, N'SRO_R_JP_RealLocal_We')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (47, N'SRO_R_CH_TestLocal_CIMO')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (48, N'SRO_R_CH_RealLocal_CIMO')

INSERT [dbo].[Content] ([nID], [szName]) VALUES (65, N'SRO_R_Global_Offical')

INSERT [dbo].[Division] ([nID], [szName], [szDBConfig]) VALUES (22, N'SRO_Vietnam_TestLocal', N'DRIVER={SQL Server};SERVER=.\SQLEXPRESS;UID=USER;PWD=PASSWORD;DATABASE=SRO_VT_ACCOUNT')

INSERT [dbo].[Farm] ([nID], [nDivisionID], [szName], [szDBConfig]) VALUES (22, 22, N'SRO_VDC-Net2E_TestIn', NULL)

INSERT [dbo].[FarmContent] ([nID], [nFarmID], [nContentID]) VALUES (2, 22, 22)

INSERT [dbo].[Module] ([nID], [szName]) VALUES (1, N'Certification')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (2, N'GlobalManager')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (3, N'DownloadServer')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (4, N'GatewayServer')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (5, N'FarmManager')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (6, N'AgentServer')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (7, N'SR_ShardManager')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (8, N'SR_GameServer')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (9, N'SR_Client')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (10, N'ServiceManager')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (11, N'MachineManager')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (12, N'JmxMsgSvr')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (13, N'JmxMessenger')

INSERT [dbo].[Module] ([nID], [szName]) VALUES (14, N'SMC')

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (1, 1, NULL, NULL, NULL, 1, 1, 0, NULL, 32000)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (2, 1, 22, NULL, NULL, 1, 2, 0, 1, 15880)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (3, 1, 22, NULL, NULL, 1, 11, 0, 2, 32002)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (4, 1, 22, NULL, NULL, 1, 3, 0, 2, 15881)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (5, 1, 22, NULL, NULL, 1, 4, 0, 2, 15779)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (6, 1, 22, 22, NULL, 1, 5, 0, 2, 15882)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (7, 1, 22, 22, 64, 1, 7, 0, 6, 15883)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (8, 1, 22, 22, 64, 1, 6, 0, 6, 15884)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (9, 0, 22, 22, 64, 1, 6, 0, 6, 15885)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (10, 0, 22, 22, 64, 1, 6, 0, 6, 15886)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (11, 0, 22, 22, 64, 1, 6, 0, 6, 15887)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (12, 0, 22, 22, 64, 1, 6, 0, 6, 15888)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (13, 0, 22, 22, 64, 1, 6, 0, 6, 15889)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (14, 0, 22, 22, 64, 1, 6, 0, 6, 15890)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (15, 0, 22, 22, 64, 1, 6, 0, 6, 15891)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (16, 1, 22, 22, 64, 1, 8, 0, 6, 15892)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (17, 0, 22, 22, 64, 1, 8, 0, 6, 15893)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (18, 0, 22, 22, 64, 1, 8, 0, 6, 15894)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (19, 0, 22, 22, 64, 1, 8, 0, 6, 15895)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (20, 0, 22, 22, 64, 1, 8, 0, 6, 15896)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (21, 0, 22, 22, 64, 1, 8, 0, 6, 15897)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (22, 0, 22, 22, 64, 1, 8, 0, 6, 15898)

INSERT [dbo].[ServerBody] ([nID], [Service], [nDivisionID], [nFarmID], [nShardID], [nMachineID], [nModuleID], [nModuleType], [nCertifierID], [nListenerPort]) VALUES (23, 0, 22, 22, 64, 1, 8, 0, 6, 15899)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (1, 1, 2, 1, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (2, 1, 3, 2, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (3, 1, 4, 2, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (4, 1, 5, 2, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (5, 1, 6, 2, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (6, 1, 7, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (7, 1, 8, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (10, 0, 9, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (11, 0, 10, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (12, 0, 11, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (13, 0, 12, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (14, 0, 13, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (15, 0, 14, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (16, 0, 15, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (17, 1, 16, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (18, 0, 17, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (19, 0, 18, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (20, 0, 19, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (21, 0, 20, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (22, 0, 21, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (23, 0, 22, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (24, 0, 23, 6, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (25, 1, 8, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (26, 0, 9, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (27, 0, 10, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (28, 0, 11, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (29, 0, 12, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (30, 0, 13, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (31, 0, 14, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (32, 0, 15, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (33, 1, 16, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (34, 0, 17, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (35, 0, 18, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (36, 0, 19, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (37, 0, 20, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (38, 0, 21, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (39, 0, 22, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (40, 0, 23, 7, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (41, 1, 8, 16, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (42, 0, 9, 16, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (43, 0, 10, 16, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (44, 0, 11, 16, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (45, 0, 12, 16, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (46, 0, 13, 16, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (47, 0, 14, 16, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (48, 0, 15, 16, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (49, 0, 8, 17, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (50, 0, 9, 17, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (51, 0, 10, 17, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (52, 0, 11, 17, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (53, 0, 12, 17, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (54, 0, 13, 17, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (55, 0, 14, 17, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (56, 0, 15, 17, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (57, 0, 8, 18, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (58, 0, 9, 18, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (59, 0, 10, 18, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (60, 0, 11, 18, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (61, 0, 12, 18, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (62, 0, 13, 18, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (63, 0, 14, 18, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (64, 0, 15, 18, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (65, 0, 8, 19, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (66, 0, 9, 19, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (67, 0, 10, 19, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (68, 0, 11, 19, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (69, 0, 12, 19, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (70, 0, 13, 19, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (71, 0, 14, 19, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (72, 0, 15, 19, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (73, 0, 8, 20, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (74, 0, 9, 20, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (75, 0, 10, 20, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (76, 0, 11, 20, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (77, 0, 12, 20, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (78, 0, 13, 20, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (79, 0, 14, 20, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (80, 0, 15, 20, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (81, 0, 8, 21, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (82, 0, 9, 21, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (83, 0, 10, 21, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (84, 0, 11, 21, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (85, 0, 12, 21, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (86, 0, 13, 21, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (87, 0, 14, 21, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (88, 0, 15, 21, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (89, 0, 8, 22, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (90, 0, 9, 22, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (91, 0, 10, 22, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (92, 0, 11, 22, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (93, 0, 12, 22, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (94, 0, 13, 22, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (95, 0, 14, 22, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (96, 0, 15, 22, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (97, 0, 8, 23, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (98, 0, 9, 23, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (99, 0, 10, 23, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (100, 0, 11, 23, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (101, 0, 12, 23, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (102, 0, 13, 23, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (103, 0, 14, 23, 0)

INSERT [dbo].[ServerCord] ([nID], [Service], [nOutletID], [nInletID], [nBindType]) VALUES (104, 0, 15, 23, 0)

INSERT [dbo].[Shard] ([nID], [nFarmID], [nContentID], [szName], [szDBConfig], [szLogDBConfig], [nMaxUser], [nShardManagerID]) VALUES (64, 22, 22, N'test', N'DRIVER={SQL Server};SERVER=.\SQLEXPRESS;UID=USER;PWD=PASSWORD;DATABASE=SRO_VT_SHARD', N'DRIVER={SQL Server};SERVER=.\SQLEXPRESS;UID=USER;PWD=PASSWORD;DATABASE=SRO_VT_SHARDLOG', 1000, 7)



ALTER TABLE [dbo].[ServerBody] ADD  CONSTRAINT [DF__ServerBody_Service]  DEFAULT ((0)) FOR [Service]

GO

ALTER TABLE [dbo].[ServerCord] ADD  CONSTRAINT [DF__ServerCord_Serive]  DEFAULT ((0)) FOR [Service]

GO

ALTER TABLE [dbo].[Farm]  WITH CHECK ADD  CONSTRAINT [FK_Farm_Division] FOREIGN KEY([nDivisionID])

REFERENCES [dbo].[Division] ([nID])

GO

ALTER TABLE [dbo].[Farm] CHECK CONSTRAINT [FK_Farm_Division]

GO

ALTER TABLE [dbo].[FarmContent]  WITH CHECK ADD  CONSTRAINT [FK_FarmContent_Content] FOREIGN KEY([nContentID])

REFERENCES [dbo].[Content] ([nID])

ON UPDATE CASCADE

GO

ALTER TABLE [dbo].[FarmContent] CHECK CONSTRAINT [FK_FarmContent_Content]

GO

ALTER TABLE [dbo].[FarmContent]  WITH CHECK ADD  CONSTRAINT [FK_FarmContent_Farm] FOREIGN KEY([nFarmID])

REFERENCES [dbo].[Farm] ([nID])

ON UPDATE CASCADE

GO

ALTER TABLE [dbo].[FarmContent] CHECK CONSTRAINT [FK_FarmContent_Farm]

GO

ALTER TABLE [dbo].[ServerMachine]  WITH CHECK ADD  CONSTRAINT [FK_ServerMachine_Division] FOREIGN KEY([nDivisionID])

REFERENCES [dbo].[Division] ([nID])

GO

ALTER TABLE [dbo].[ServerMachine] CHECK CONSTRAINT [FK_ServerMachine_Division]

GO

ALTER TABLE [dbo].[Shard]  WITH CHECK ADD  CONSTRAINT [FK_Shard_Content] FOREIGN KEY([nContentID])

REFERENCES [dbo].[Content] ([nID])

ON UPDATE CASCADE

GO

ALTER TABLE [dbo].[Shard] CHECK CONSTRAINT [FK_Shard_Content]

GO

ALTER TABLE [dbo].[Shard]  WITH CHECK ADD  CONSTRAINT [FK_Shard_Farm] FOREIGN KEY([nFarmID])

REFERENCES [dbo].[Farm] ([nID])

ON UPDATE CASCADE

GO

ALTER TABLE [dbo].[Shard] CHECK CONSTRAINT [FK_Shard_Farm]

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_GetContentList]

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;




END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_GetDivisionList]

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;




END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_GetFarmContentList]

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;




END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_GetFarmList]

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;




END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_GetModuleList]

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;




END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_GetServerBodyList]

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;




END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_GetServerCordList]

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;




END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_GetServerMachineList]

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;




END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_GetShardList]

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;




END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_UpdateAgentCount]

	-- Add the parameters for the stored procedure here

	@count int

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;



	if(@count=1)

	begin

	Update ServerBody Set Service=0 where nID >7

	Update ServerBody set Service=1 where nID=8 or nID=16



	Update ServerCord Set Service=0 where nID >6

	Update ServerCord set Service=1 where (nOutletID=8 and nInletID between 6 and 7)OR (nOutletID=8 and nInletID=16) or nOutletID=16

	end

		if(@count=2)

	begin

	Update ServerBody Set Service=0 where nID >7

	Update ServerBody set Service=1 where nID between 8 and 9 or nID between 16 and 17



	Update ServerCord Set Service=0 where nID >6

	Update ServerCord set Service=1 where (nOutletID between 8 and 9  and nInletID between 6 and 7 )OR (nOutletID between 8 and 9  and nInletID between 16 and 17) or nOutletID between 16 and 17

	end

			if(@count=3)

	begin

	Update ServerBody Set Service=0 where nID >7

	Update ServerBody set Service=1 where nID between 8 and 10 or nID between 16 and 18



	Update ServerCord Set Service=0 where nID >6

	Update ServerCord set Service=1 where (nOutletID between 8 and 10  and nInletID between 6 and 7 )OR (nOutletID between 8 and 10  and nInletID between 16 and 18) or nOutletID between 16 and 18

	end

				if(@count=4)

	begin

	Update ServerBody Set Service=0 where nID >7

	Update ServerBody set Service=1 where nID between 8 and 11 or nID between 16 and 19



	Update ServerCord Set Service=0 where nID >6

	Update ServerCord set Service=1 where (nOutletID between 8 and 11  and nInletID between 6 and 7 )OR (nOutletID between 8 and 11  and nInletID between 16 and 19) or nOutletID between 16 and 19

	end

					if(@count=5)

	begin

	Update ServerBody Set Service=0 where nID >7

	Update ServerBody set Service=1 where nID between 8 and 12 or nID between 16 and 20



	Update ServerCord Set Service=0 where nID >6

	Update ServerCord set Service=1 where (nOutletID between 8 and 12  and nInletID between 6 and 7 )OR (nOutletID between 8 and 12  and nInletID between 16 and 20) or nOutletID between 16 and 20

	end



						if(@count=6)

	begin

	Update ServerBody Set Service=0 where nID >7

	Update ServerBody set Service=1 where nID between 8 and 13 or nID between 16 and 21



	Update ServerCord Set Service=0 where nID >6

	Update ServerCord set Service=1 where (nOutletID between 8 and 13  and nInletID between 6 and 7 )OR (nOutletID between 8 and 13  and nInletID between 16 and 21) or nOutletID between 16 and 21

	end

						if(@count=7)

	begin

	Update ServerBody Set Service=0 where nID >7

	Update ServerBody set Service=1 where nID between 8 and 14 or nID between 16 and 22



	Update ServerCord Set Service=0 where nID >6

	Update ServerCord set Service=1 where (nOutletID between 8 and 14  and nInletID between 6 and 7 )OR (nOutletID between 8 and 14  and nInletID between 16 and 22) or nOutletID between 16 and 22

	end

						if(@count=8)

	begin

	Update ServerBody Set Service=0 where nID >7

	Update ServerBody set Service=1 where nID between 8 and 15 or nID between 16 and 23



	Update ServerCord Set Service=0 where nID >6

	Update ServerCord set Service=1 where (nOutletID between 8 and 15  and nInletID between 6 and 7 )OR (nOutletID between 8 and 15  and nInletID between 16 and 23) or nOutletID between 16 and 23

	end



END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_UpdateShardMaxUser]

	-- Add the parameters for the stored procedure here

	@nID int,

	@nMaxUser smallint

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;



    -- Insert statements for procedure here

	UPDATE Shard SET nMaxUser = @nMaxUser  WHERE nID = @nID

END

GO

SET ANSI_NULLS ON

GO

SET QUOTED_IDENTIFIER ON

GO

-- =============================================

-- Author:		<Author,,Name>

-- Create date: <Create Date,,>

-- Description:	<Description,,>

-- =============================================

CREATE PROCEDURE [dbo].[_UpdateShardName]

	-- Add the parameters for the stored procedure here

	@nID int,

	@szName varchar(32)

AS

BEGIN

	-- SET NOCOUNT ON added to prevent extra result sets from

	-- interfering with SELECT statements.

	SET NOCOUNT ON;



    -- Insert statements for procedure here

	UPDATE Shard SET szName = @szName  WHERE nID = @nID

END

GO

USE [master]

GO

ALTER DATABASE [SRO_CERTIFICATION] SET  READ_WRITE 

GO



PRINT 'SRO_CERTIFICATION created.';

GO

