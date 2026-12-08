# oculus_reader

This is the active maintenance fork of the RAIL lab's oculus_reader. This version adds support for Quest 3 and updated OpenXR SDKs.

## ⚠️ Project Status: Quest 3 Support (Beta)

**Active Development:** I am the original creator of `oculus_reader`. I have launched this fork to provide support for the **Meta Quest 3** and modern OpenXR standards.

**Hardware Pledge:** Development for Quest 3 is currently ongoing. I am seeking a hardware pledge for integration testing to ensure a stable release.

**Support the Development:**
* **GitHub Sponsors:** [Click here to sponsor](https://github.com/sponsors/jborbik)
*   **PayPal (EUR):** [paypal.me/JBOrbik](https://paypal.me/JBOrbik)
*   **PayPal (USD):** [paypal.me/JedrzejOrbik](https://paypal.me/JedrzejOrbik)

Until the hardware is secured, please create issues if the software does not behave on-par with the original implementation from [rail-berkeley/oculus_reader](https://github.com/rail-berkeley/oculus_reader).

## Fixed headset (placed on a table)

Horizon OS degrades tracking on a still, unworn headset (pose freezes or jumps, empty `&` lines).
Set up each headset once (tested on Quest 2):

1. **Proximity sensor**: the reader keeps it "worn" at startup (`automation_disable` + `prox_close`
   broadcasts). Use `set_restore_sleep_on_stop(false)` so the headset doesn't sleep on stop (after a
   sleep, SLAM stays in 3DoF until the headset is moved).
2. **Inactive headset heuristic** (stops 6DoF tracking when the headset is still), then reboot:
   ```bash
   adb shell device_config put oculus_shared_os_services oculus_enable_6dof_inactive_heuristic false
   ```
3. **Keep Meta's config sync from resetting it** (undo with `none`):
   ```bash
   adb shell device_config set_sync_disabled_for_tests persistent
   ```
4. **Boundary**: after a reboot, wear the headset once and confirm a boundary. The sideloaded app shows
   "App name unavailable": choose *Continue*. While a system dialog is open the app sends empty lines.
5. **Controllers** must stay in the cameras' view; avoid infrared sources facing the headset.

Diagnose with `adb logcat | grep -E "no 6dof|DOFF|3DoF|MatchedLeds"`.

### Data sent by the app

- **Frame**: poses are in the OpenXR `LOCAL` space (gravity aligned, fixed in the room during a session).
  Its heading comes from the headset pose at app start: a Quest -> robot calibration only holds if the
  headset is put back in the same pose before launching.
- **Tracking flag**: each controller's buttons end with `rightPosTracked 0|1` / `leftPosTracked 0|1`
  (`0` = position estimated, controller out of view; don't follow it).
- **Velocity**: `rightVel vx vy vz wx wy wz` / `leftVel ...` after the tracking flag (m/s, rad/s, same frame
  as the poses, from the controller IMU; absent if the runtime has none). It lags the pose by ~3 frames: the
  pose is predicted to the display time, the velocity is not.
- **Rate**: one message per frame. The app requests the highest refresh rate the headset offers
  (120 Hz on Quest 3).

### Building the APK

Requires JDK 17 and the Android SDK (`platforms;android-32`, `build-tools;34.0.0`,
`ndk;27.0.12077973`, `cmake;3.22.1`), plus `git` (dependencies are fetched by CMake):
```bash
export ANDROID_SDK_ROOT=~/Android/Sdk
cd app && ./gradlew assembleDebug
adb install -r build/outputs/apk/debug/OculusTeleop-debug.apk
```
An APK signed with another key must be uninstalled first (`adb uninstall com.rail.oculus.teleop`).

-------------------

# Original README from [rail-berkeley/oculus_reader](https://github.com/rail-berkeley/oculus_reader):
This repository provides the tool to read the position and pressed button from the Oculus Quest device.

Oculus reader consits of two elements: python script which receives the readings from the APK and the APK itself. Currently the pose of the controllers and pressed buttons are transfered from the APK. This behavior can be extended using provided APK [source code](app).

## Clone the repository

To pull the APK correctly, Git LFS has to be configured before cloning the repository. The installation is described here https://git-lfs.github.com. On Ubuntu follow these steps:

```bash
curl -s https://packagecloud.io/install/repositories/github/git-lfs/script.deb.sh | sudo bash
sudo apt-get install git-lfs
git lfs install # has to be run only once on a single user account
```

Now you can clone this repository either with HTTPS or SSH.

If you decide to use the HTTPS protocol, you can reduce the number of authentification prompts when pushing/pulling caused by Git LFS with:

```bash
git config lfs.https://github.com/jborbik/oculus_reader.git/info/lfs.locksverify false
```

This command has to be run from the repository workspace.

## Setup of the ADB

[ADB](https://developer.android.com/studio/command-line/adb) is required for the communication between Oculus Quest and the python reader script.

To install ADB on Ubuntu run:

```
sudo apt install android-tools-adb
```

On other systems follow the steps from the 'app' folder.

### Set up of a new Oculus Quest device

[!WARNING]
This section needs to be updated.

1. Determine your Oculus Quest account name:
If you haven’t used Oculus Quest before, start it and follow the steps to create your profile and get yourself started. Otherwise follow these steps to find out your username:
    1. Go to: [https://www.oculus.com/](https://www.oculus.com/) 
    2. Log in to account:
    ![image_0](https://user-images.githubusercontent.com/14967831/106832581-c7288f00-6646-11eb-91e0-3b74e81a58ba.png)
    3. After logging in **select your profile again** in top right corner and select **‘Profile’**
    ![image_1](https://user-images.githubusercontent.com/14967831/106832585-c859bc00-6646-11eb-9a3d-3a55f844ee37.png)
    4. You will be able to see your username on the following screen:
    ![image_2](https://user-images.githubusercontent.com/14967831/106832678-f7702d80-6646-11eb-823e-1001d6bffe01.png)
2. Enable Oculus Quest development mode:
    1. If you belong to RAIL, inform me (Jedrzej Orbik) that you need to join the development organization. This is required to activate debugging mode on the device. Otherwise create your own organization <https://developer.oculus.com/manage/organizations/create/> and fill in the appropriate informaiton.
    2. Turn on the device you want to use for development.
    3. Open the Oculus app on your phone and then go to **Settings**.
    4. Tap the device and then go to **More Settings** > **Developer Mode**.
    5. Turn on the **Developer Mode** toggle.
    6. Connect your device to your computer using a USB-C cable and then wear the device.
    7. Accept **Allow USB Debugging** and **Always allow from this computer** when prompted to on the device.  
        ![image_3](https://user-images.githubusercontent.com/14967831/104061507-048d2e80-51f9-11eb-8327-7917f6a1ab60.png)  
    8. (Windows only) Install the Oculus ADB Drivers
        1. Download [the zip file containing the driver](https://developer.oculus.com/downloads/package/oculus-adb-drivers/).
        2. Unzip the file.
        3. Right-click on the .inf file and select **Install**.

## How to run the code

If you intend to use the precompiled APK with the predefined behavior, where the position and the pressed buttons are transferred, please follow the steps from the [scripts folder](oculus_reader/README.md). If you plan to extend the app, please read the README from the [app folder](app/README.md).

### Communication using the USB cable (easier to set up)

1. Connect Oculus Quest to PC with USB cable. This is required to establish the connection.
2. Run the exemplary file: `python oculus_reader/reader.py`
3. (optionally) If ROS is installed on your machine, the current transformation can be visualized using the script [visualize_oculus_transforms.py](oculus_reader/visualize_oculus_transforms.py).

### Communication over the network (more portable)

1. Make sure that Oculus Quest is connected to the same network as the computer.
2. Connect Oculus Quest to PC with USB cable. This is required to establish the connection.
3. Put on the headset and allow the permission as requested.
4. Verify that a device is visible with: `adb devices`. The expected output:  
`List of devices attached`  
`    ce0551e7                device`
5. Check the IP address of the headset:  
    `adb shell ip route`  
    Expected output:  
    `10.0.30.0/19 dev wlan0  proto kernel  scope link  **src **10.0.32.101`
6. Read the IP address of the device standing after `**src`.
7. Provide the IP address when creating OculusReader object.
8. Run the exemplary file: `python oculus_reader/reader.py`
9. (optionally) If ROS is installed on your machine, the current transformation can be visualized using the script [visualize_oculus_transforms.py](oculus_reader/visualize_oculus_transforms.py).

### Stopping the app from adb
It is possible to stop the app from adb. Use: `adb shell am force-stop com.rail.oculus.teleop`

## Citation

If you find this work helpful, please consider citing it using the following reference:
```
@misc{OrbikEbert2021OculusReader,
  author = {Jedrzej Orbik, Frederik Ebert},
  title = {Oculus Reader: Robotic Teleoperation Interface},
  year = {2021},
  url = {https://github.com/rail-berkeley/oculus_reader},
  note = {Accessed: YYYY-MM-DD}
}
```
