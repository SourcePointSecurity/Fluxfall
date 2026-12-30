# Rebuilding this release

A clean checkout restored 18,957 files and kept the 3,675 that already matched. Every one of the 22,632 project entries matched the release archive by size and SHA-256. A second restore kept all files and added none. Blender 5.3 reopened the 201 source scenes without modifying them, and Unreal Engine 5.9 built the editor module from the restored project.

Each resolution below ran twice offscreen in Unreal Editor with a separate temporary profile. Both runs exercised mode selection, save slots, operator selection and the confirmation needed to delete a slot. All 28 screenshot pairs passed comparison. On a 4:3 screen, the operator portrait crops more tightly at the shoulder.

| Resolution | Starts | Screen captures |
| --- | ---: | ---: |
| 1280 × 720 | 2 | 8 |
| 1440 × 900 | 2 | 8 |
| 1440 × 1080 | 2 | 8 |
| 1600 × 900 | 2 | 8 |
| 1920 × 1080 | 2 | 8 |
| 2560 × 1080 | 2 | 8 |
| 2560 × 1440 | 2 | 8 |

These runs used simulated input. They do not measure physical controller feel or test the Windows executable running on a second machine.
