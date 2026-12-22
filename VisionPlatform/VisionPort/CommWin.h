/**
 * @file CommWin.h
 * @brief Windows 套接字与系统头。先含 winsock2，再含 windows.h，避免顺序冲突
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_PORT_WIN_H
#define VISION_PORT_WIN_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#endif
