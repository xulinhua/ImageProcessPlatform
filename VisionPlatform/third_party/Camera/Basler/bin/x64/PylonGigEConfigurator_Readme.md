# Overview of the pylon GigE Configurator

This topic gives you an overview of the pylon GigE Configurator.

The pylon GigE Configurator is part of the [Basler pylon Camera Software Suite](https://www.baslerweb.com/en/products/software/). The tool optimizes the parameters and settings of your network adapters and cameras for your operating system (Windows or Linux).

You can use the GigE Configurator either via pylon Viewer (under **Tools**) for standard use cases, or via its command line interface (CLI) for advanced use cases.

## Opening the Command Line Version of the GigE Configurator

To open the command line version of the pylon GigE Configurator:

1. Make sure pylon version 7.1 or higher is installed.
2. Open a command line.
3. On the command line, navigate to your pylon installation directory, e.g., **%programfiles%\Basler\pylon x\Runtime\x64** (Windows) or **/opt/pylon x/bin** (Linux).
4. Run **PylonGigEConfigurator** from the command line.

!!! info
    * For a local network adapter configuration, the pylon GigE Configurator needs to be started with admin or sudo rights.
    * To avoid network conflicts, make sure only cameras are connected to your network adapter or switch.

## Supported Operating Systems

The pylon GigE Configurator supports the following operating systems:

* Windows 64 bit
* Linux x86_64
* Linux AArch64

!!! info
    On Linux, the **ethtool** and **network-manager** packages must be installed before running the pylon GigE Configurator. If necessary, install them using following commands:
    ```
    sudo apt install network-manager
    sudo apt install ethtool
    ```

## Supported GigE Adapters

The pylon GigE Configurator supports the following GigE adapters:

* All 1 GigE network adapters
* All Basler 5/10 GigE network adapters

For information about Basler's network adapters, see the [Basler website](https://www.baslerweb.com/en/products/acquisition-cards/gige-interface-cards/#accessory_overview__pc_karten).

## Supported Cameras

The pylon GigE Configurator supports all GigE cameras manufactured by Basler AG.

## Commands

The tool accepts the following commands and options:

| Command    | Explanation                                                                                                                                         |
| ---------- | --------------------------------------------------------------------------------------------------------------------------------------------------- |
| `list`     | Displays a list of active network adapters and their current configuration.                                                                         |
| `auto-ip`  | Configures the IP addresses and subnet masks of network adapters and attached cameras.                                                              |
| `auto-opt` | Optimizes network adapters and system settings (e.g., Jumbo Frames, Interrupt Moderation Rate, Receive Descriptors, RSS/CPU Core Affinity) for best streaming performance. |
| `auto-all` | Runs both auto-opt and auto-ip.                                                                                                                     |

| Option                         | Explanation                                                                                                                             |
| ------------------------------ | --------------------------------------------------------------------------------------------------------------------------------------- |
| `-h` or `--help`               | Show help.                                                                                                                              |
| `-l` or `--log <filename>`     | Log to the file specified. Defaults to **<TEMP\>/<appname\>_<timestamp\>.log**.                                                         |
| `-n` or `--dry-run`            | [Dry-run mode](#dry-run-mode-of-the-pylon-gige-configurator). Don't actually set the parameters, only validate them.                    |
| `-a` or `--adaptername <name>` | Enforce assigning an IP address and/or optimizing the settings of the specified adapter.                                                |
| `--class <A, B, C>`            | When setting IP addresses, use private addresses from the specified network class. Valid network classes are A, B, or C. Defaults to C. |
| `--cpu-count <1, 2, 4, 8>`     | Windows only. Available for `auto-opt` and `auto-all`. Number of RSS CPU cores to be used for streaming. See [Receive-Side Scaling (RSS) and CPU Core Affinity](#receive-side-scaling-rss-and-cpu-core-affinity-windows-only) for details. |
| `--verbose`                    | Enable verbose (debug-level) log output. Available for all commands.                                                                    |

### Examples

```bash
PylonGigEConfigurator list

PylonGigEConfigurator auto-all -h

PylonGigEConfigurator auto-ip -a "Ethernet 2" --class C
```

# Optimizing the System Using the pylon GigE Configurator

The auto-all command optimizes your GigE network and camera setup in a single step.

| Command Syntax                                              |
| ----------------------------------------------------------- |
| `PylonGigEConfigurator auto-all [-a <name> ...] [--class <A | B | C>] [--cpu-count <1|2|4|8>] [--verbose] [-n] [-h] [-l <filename>]` |

## How It Works

Executing the `auto-all` command does the following:

1. Runs the `auto-ip` command to [configure the IP addresses](#configuring-the-ip-address-using-the-pylon-gige-configurator) and subnet masks of network adapters and attached cameras.
2. Runs the `auto-opt` command to [configure your network adapters](#configuring-network-settings-using-the-pylon-gige-configurator) and your system settings for best streaming performance.

For more information, see the documentation for both commands.

# Configuring the IP Address Using the pylon GigE Configurator

The auto-ip command configures the IP addresses and subnet masks of network adapters and attached cameras.

| Command Syntax                                             |
| ---------------------------------------------------------- |
| `PylonGigEConfigurator auto-ip [-a <name> ...] [--class <A | B | C>] [--verbose] [-n] [-h] [-l <filename>]` |

The `auto-ip` command scans all local GigE network adapters and checks for connected cameras. If no camera has been detected, the given adapter is skipped and won't be configured.

Then, the tool configures the IP addresses of all GigE network adapters with connected cameras in ascending order.

You can force the IP configuration of a network adapter by using the `-a` option, followed by the adapter's name. In this case, the adapter will always be configured, regardless of whether a camera is connected or not.

Also, you can configure a network adapter within other class address ranges, e.g., class **A** or class **B**. To do so, use the the `--class` option followed by the class type, e.g., `--class B`.

If you omit the `--class` option, the tool automatically uses the address range from network class **C**, e.g., 192.168.xxx.xxx.

## Examples

```
PylonGigEConfigurator auto-ip
PylonGigEConfigurator auto-ip -a "Ethernet 2" -a "Ethernet 3"
PylonGigEConfigurator auto-ip -a "Ethernet 2" --class C
```

# Configuring Network Settings Using the pylon GigE Configurator

The auto-opt command optimizes your network adapters and your system settings for best streaming performance.

| Command Syntax                                                             |
| -------------------------------------------------------------------------- |
| `PylonGigEConfigurator auto-opt [-a <name> ...] [--cpu-count <1|2|4|8>] [--verbose] [-n] [-h] [-l <filename>]` |

The `auto-opt` command scans all local GigE network adapters and checks for connected cameras. If no camera has been detected, the given adapter is skipped and won't be configured.

Then, the tool optimizes all GigE network adapters with connected cameras in ascending order.

You can force the optimization of a network adapter by using the `-a` option, followed by the adapter's name. In this case, the adapter will always be configured, regardless of whether a camera is connected or not.

## Optimized Parameters

### Windows

On Windows, the `auto-opt` command optimizes the following parameters:

| Parameters                | Description                                                                                                                                                                                            |
| ------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Jumbo Packet Size         | Size of the Jumbo Packets, i.e., Ethernet packets that exceed the standard packet size of 1518 bytes.<br/>For Marvell/Aquantia AQtion adapters, **16000** is attempted when offered by the driver. If unavailable or not applied, the driver's reported maximum is used. Intel I226 adapters use the largest available value at or below **9000**. For adapters with an unrecognized chipset, the driver's own reported maximum is used. |
| Receive Buffers           | Buffer size of system memory that can be used by the adapter for received packets.<br/>Will be set to the **maximum** possible value, or to **2048** if the driver doesn't provide a registry setting. |
| Interrupt Moderation      | Will be set to `ON`, if available.                                                                                                                                                                     |
| Interrupt Moderation Rate | Number of interrupts per second.<br/>Will be set to **Extreme**, or to the current value if the driver doesn't provide a registry setting.                                                             |
| Energy-Efficient Ethernet (EEE) | Can cause link transitions during idle periods that may lead to connection/transmission errors with GigE Vision cameras.<br/>Will be set to **OFF**, if available, via the standard NDIS advanced property. The original value is restored when the tool closes or detaches the adapter. If no EEE control is exposed by the driver, this step is skipped. |
| pylon Buffer Count        | Number of continuous-shot grab buffers allocated by pylon itself (the **Maximum Number of Buffers** value in pylon Viewer's **Stream Parameters** category writes to `MinNumBufferContinuousShot`).<br/>Will be increased to a minimum of **40** if a smaller value, or none, is currently configured. |
| Receive-Side Scaling (RSS) and CPU Core Affinity | Distributes incoming packet processing for each camera's network adapter across dedicated CPU cores. See [Receive-Side Scaling (RSS) and CPU Core Affinity](#receive-side-scaling-rss-and-cpu-core-affinity-windows-only) below for details. |

Every parameter written by `auto-opt` is read back from the actual driver/registry state after activation and compared against the requested value. Other parameter mismatches are logged as warnings. If RSS placement is not honored, the original RSS placement and queue count are restored and a warning is logged while unrelated optimizations remain in force. Restore failures are reported as errors.

### Receive-Side Scaling (RSS) and CPU Core Affinity (Windows Only)

On CPUs with Intel's Efficient-/Performance-core architecture (Intel Core 12th Gen and later), the `auto-opt` and `auto-all` commands automatically bind each camera-connected network adapter's RSS traffic to one of the CPU's Efficient-cores (E-cores), one adapter per core. This keeps image acquisition off the Performance-cores (P-cores), so an image processing application can run on the P-cores with less contention from network interrupt handling.

If the CPU doesn't report any Efficient-cores, the tool falls back to spreading each adapter across one of the last logical cores of the system instead and logs a warning that no Efficient-core topology was detected.

On Windows systems with multiple processor groups, this fallback selects cores from group 0 only. If there are more adapters than available group-0 cores, the remaining adapters are warned about that and left without explicit RSS placement.

If more cameras are connected than dedicated Efficient-cores are available, up to two camera adapters may share the same core rather than leaving the surplus adapters without any placement. No core is ever shared by more than two adapters.

Use `--cpu-count` to change the number of RSS CPU cores requested per adapter (default: **1**). Placement is only attempted if `Get-NetAdapterRss` reports a restorable initial base including maximum number of cores, queue count, and processor group. Otherwise, placement is skipped with a warning. RSS enablement and other optimizations can continue. Placement uses `Set-NetAdapterRss` and verifies its live base and maximum, not just the cmdlet exit code. The effective queue count is also checked: a driver may retain its original number of queues even if the requested core placement succeeds, in which case a warning identifies the difference. If placement is rejected, the original RSS state is restored and the other adapter optimizations remain in force. If the adapter uses the `Balanced` RSS profile (the default on hybrid-CPU systems with newer Windows 11 builds and NetAdapterCx drivers), Windows ignores explicit core placement without reporting an error. In that case, the profile is switched to `NUMAStatic` for the placement and logged, and the original profile is restored if the placement has to be rolled back. Other profiles, and systems without this profile such as Windows 10, are not changed. In dry-run mode, it reports the intended placement without making an RSS write.

### Linux

On Linux, the `auto-opt` command optimizes the following parameters:

| Parameters                | Description                                                                                                                                                                                                                                                                                                                                                                                                                                                            |
| ------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Maximum Transmission Unit | Largest size of an Ethernet packet that can be sent over a TCP/IP networking connection.<br/>Will be set to the **maximum** possible value.                                                                                                                                                                                                                                                                                                                            |
| rtprio                    | Modifies whether a process has realtime or idle priority.<br/>Will be set to **99** in **/etc/security/limits.conf**.                                                                                                                                                                                                                                                                                                                                                  |
| rp_filter                 | Checks the routing table against the source address of incoming packets. This ensures that packets are coming from the interface as defined in the routing table.<br/>In **/etc/sysctl.conf**, the `net.ipv4.conf.<network name>.rp_filter` and `net.ipv4.conf.all.rp_filter` values will be set to **0**.                                                                                                                                                             |
| rmem_max                  | Size of the buffer that receives UDP packets.<br/>In **/etc/sysctl.conf**, the `net.core.rmem_max` value will be set to **33554432**.                                                                                                                                                                                                                                                                                                                                  |
| ringbuffer                | The ring buffer is a circular buffer that stores incoming packets to prevent buffer overflow. For this parameter to be set, you must install **ethtool** first (see [Supported Operating Systems](#supported-operating-systems).<br/>Will be set to **4096** for every GigE adapter. The pylon GigE Configurator also adds or modifies a network startup script in **/etc/NetworkManager/dispatcher.d/pre-up.d/basler-network-config** to make the settings permanent. |
| Interrupt Moderation Rate | Number of interrupts per second. For this parameter to be set, you must install **ethtool** first (see [Supported Operating Systems](#supported-operating-systems).<br/>Will be set to **84** for every GigE adapter. pylon GigE Configurator also adds or modifies a network startup script in **/etc/NetworkManager/dispatcher.d/pre-up.d/basler-network-config** to make the settings permanent.                                                                    |
| Energy-Efficient Ethernet (EEE) | Can cause link transitions during idle periods that may lead to connection/transmission errors with GigE Vision cameras. For this parameter to be set, you must install **ethtool** first (see [Supported Operating Systems](#supported-operating-systems).<br/>Will be set to **off** for every GigE adapter that advertises EEE support; adapters that don't are skipped without error. pylon GigE Configurator also adds or modifies a network startup script in **/etc/NetworkManager/dispatcher.d/pre-up.d/basler-network-config** to make the setting permanent. There is no restore on tool exit. |

!!! info
    You may have to reboot your computer after optimization (Linux only).

## Examples

```
PylonGigEConfigurator auto-opt

PylonGigEConfigurator auto-opt -a "Ethernet 2"

PylonGigEConfigurator auto-opt --cpu-count 2
```

# Dry-run Mode of the pylon GigE Configurator

The dry-run mode of the pylon GigE Configurator allows you to validate the changes to your system before applying them.

In dry-run mode, the pylon GigE Configurator shows you all configuration and optimization steps that will be performed when you execute the tool.

You can enable dry-run mode by using the `-n` or `--dry-run` option with any command.

## Examples

```
PylonGigEConfigurator auto-all -n

PylonGigEConfigurator auto-ip -n

PylonGigEConfigurator auto-opt -n
```

# Logging Changes Made by the pylon GigE Configurator

The pylon GigE Configurator allows you to create log files for diagnostics.

| Command Syntax                                                             |
| -------------------------------------------------------------------------- |
| `PylonGigEConfigurator auto-opt [-a <name> ...] [--cpu-count <1|2|4|8>] [-n] [-h] [-l <filename>]` |

You can log all changes made by pylon GigE Configurator with the `-l` or `--log` option. If you want to log the changes to a user-defined file and directory, append the file name, e.g., `-l log.txt`.

By default, pylon GigE Configurator logs all changes into a log file in the **temp** folder, e.g.,:

- Windows : **%TEMP%\PylonGigEConfigurator_<timestamp\>.log**
- Linux : **~/.local/temp/PylonGigEConfigurator_<timestamp\>.log**

## Example

```
PylonGigEConfigurator auto-all -l log.txt
```
