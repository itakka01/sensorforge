#pragma once

// ============================================================================
// SensorForge release identity
// ============================================================================
//
// This is the human/project release number for the complete source tree.
// It is intentionally separate from:
//   - SENSORFORGE_CORE_VERSION in branding.h (product/core compatibility)
//   - __DATE__ / __TIME__ (individual compiler build timestamp)
//   - API protocol versions (sync_api.cpp)
//
// Release workflow:
//   1. Increment SENSORFORGE_RELEASE_NUMBER / SENSORFORGE_RELEASE_TAG.
//   2. Update SENSORFORGE_RELEASE_DATE and SENSORFORGE_RELEASE_SUMMARY.
//   3. Add the release to CHANGELOG.md.
//   4. Commit the complete project to Git.
//   5. Create a Git tag with exactly SENSORFORGE_RELEASE_TAG (for example v87-beta42).
//
// The same release tag is written to the firmware boot log and shown in
// WebConfig, so a running device can be mapped back to the exact Git tag.

#define SENSORFORGE_RELEASE_NUMBER 88
#define SENSORFORGE_RELEASE_TAG "v88-beta195"
#define SENSORFORGE_RELEASE_DATE "2026-12-20"
#define SENSORFORGE_RELEASE_SUMMARY \
    "v87 stable: cluster capture synchronised to the sensor frame clock (frame starts within ~0.1 ms), signed cluster OTA, camera reference profiles."

// Current source-tree stage. v88-beta195: production firmware key (key ring PROD + DEV), no factory password for access protection.
#define SENSORFORGE_WORKTREE_STAGE "v88-beta195"
#define SENSORFORGE_WORKTREE_DATE "2026-12-20"
#define SENSORFORGE_WORKTREE_SUMMARY \
    "v87 stable: frame-clock capture sync, sharp/instant capture, shot ZIP download, image orientation select, camera reference profiles."
