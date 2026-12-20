#pragma once

#include <Arduino.h>
#include <WebServer.h>

// "Hilfe & Support" (/support, reached via the "?" in the page header):
//   1. download a diagnostic package (/support_diag, ZIP: device status,
//      settings without secrets, end of the log),
//   2. open the help page at care.exapan.net (help videos + "report a
//      problem" with upload of the package) in a new browser tab.
// Also offers the trial extension and a quote request. The device itself
// never sends anything; all links are opened by the user's browser.
// Admin only (default route policy).
void webconfigSupportRegisterRoutes(WebServer &server, String (*htmlHeader)(), String (*htmlFooter)());
