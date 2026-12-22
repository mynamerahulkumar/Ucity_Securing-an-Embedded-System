# User Role Matrix

This matrix assigns permissions for the embedded-device architecture. Field devices collect data, a central server stores and distributes updates, and people interact with the system through three accounts.

## Accounts

1. **Device Operator** — works with deployed devices day to day.
2. **System Administrator** — owns configuration, software updates, and device lifecycle.
3. **Data Viewer** — reviews collected data and does not operate devices.

## Functions

1. View collected data
2. Collect device data
3. Change device configuration
4. Update device software
5. Disable devices

## Permission matrix

| Function | Device Operator | System Administrator | Data Viewer |
|---|---|---|---|
| View collected data | Allow | Allow | Allow |
| Collect device data | Allow | Allow | Deny |
| Change device configuration | Deny | Allow | Deny |
| Update device software | Deny | Allow | Deny |
| Disable devices | Deny | Allow | Deny |

`Allow` means the role may perform the function. `Deny` means the role must not perform the function.

## Least-privilege rationale

### Device Operator

- **View collected data: Allow.** Operators need current readings to confirm a device is healthy while they are on site.
- **Collect device data: Allow.** Collection is an operational task. Operators start or confirm data collection without changing how the device is configured.
- **Change device configuration: Deny.** Configuration changes can alter safety limits or reporting behaviour. That authority stays with administrators.
- **Update device software: Deny.** Software updates can replace the running firmware. Operators should not install packages.
- **Disable devices: Deny.** Taking a device offline is a lifecycle action with operational impact beyond day-to-day collection.

### System Administrator

- **View collected data: Allow.** Administrators need the same operational picture as operators when diagnosing faults.
- **Collect device data: Allow.** Administrators may need to trigger collection while investigating a device.
- **Change device configuration: Allow.** Administrators are responsible for approved configuration changes.
- **Update device software: Allow.** Only administrators may install a verified software update.
- **Disable devices: Allow.** Only administrators may disable a device for maintenance, compromise response, or decommissioning.

### Data Viewer

- **View collected data: Allow.** This is the only function the role needs.
- **Collect device data: Deny.** Viewers consume existing data and should not start collection jobs.
- **Change device configuration: Deny.** Viewers have no operational control of devices.
- **Update device software: Deny.** Viewers must not install firmware or software packages.
- **Disable devices: Deny.** Viewers must not change device availability.

## Notes

Permissions are assigned by job need, not by convenience. A role receives a permission only when the function is required for that role's work. Authentication in later project steps identifies the user; this matrix defines what that user is allowed to do after login.
