#pragma once

// The billing pages the game servers call over HTTP, served by this module on its own
// Winsock listener thread (the framework has no HTTP server):
//
// * GET /billing_serverstate.asp            -> "1"
// * GET /billing_silkdatacall.asp?JID=<n>   -> "1:<own>,<gift>,<mileage>,<md5>" or an
//   error code (-1 DB connection failed, -2 JID missing, -3 query failed, -4 user not
//   found, -5 no silk hash key), the md5 of "<JID>.<own>.<gift>.<mileage>.<key>".
//
// Addresses outside the white lists (Server.cfg BillingWhitelistIPs /
// BillingWhitelistHosts of the "Certification" block) get 403, unknown pages 500.

// Starts the billing listener from the Server.cfg values (BillingIP, BillingPort,
// BillingWhitelistIPs, BillingWhitelistHosts, SilkDataHashKey, AccountDBConfig pool).
// Without a BillingPort the pages are disabled. False when the listener cannot be made.
bool BillingServer_Start();

// Closes the listener and waits for the accept thread.
void BillingServer_Stop();
