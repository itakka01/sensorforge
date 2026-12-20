#pragma once

#include <Arduino.h>
#include <WebServer.h>

// Coordinator page "Lizenzen im Cluster" (/cluster_licenses): hardware ids and
// licence state of every device, download of all hardware ids (one per line,
// for the licence issuer) and distribution of a collective code file (one IL1
// code per line, '#' = comment) to the matching devices (SFJL1, cluster.h).
// GET /cluster_licenses_status (JSON), GET /cluster_licenses_hwids (text),
// POST /cluster_licenses_action (action=query | apply&codes=…). Admin only.
void webconfigClusterLicenseRegisterRoutes(WebServer &server, String (*htmlHeader)(), String (*htmlFooter)());
