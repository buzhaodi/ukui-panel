/*
 *
 *  * Copyright (C) 2023, KylinSoft Co., Ltd.
 *  *
 *  * This program is free software: you can redistribute it and/or modify
 *  * it under the terms of the GNU General Public License as published by
 *  * the Free Software Foundation, either version 3 of the License, or
 *  * (at your option) any later version.
 *  *
 *  * This program is distributed in the hope that it will be useful,
 *  * but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  * GNU General Public License for more details.
 *  *
 *  * You should have received a copy of the GNU General Public License
 *  * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *  *
 *  * Authors: iaom <zhangpengfei@kylinos.cn>
 *
 */

//
// Created by zpf on 2023/6/28.
//

#include "utils.h"
#include <mutex>
#include <application-info.h>
#include "window-manager.h"
static UkuiSearch::ApplicationInfo *applicationInfo = nullptr;
static std::once_flag flag;
UkuiSearch::ApplicationInfo *getApplicationInfo()
{
    std::call_once(flag, [ & ] {
        applicationInfo = new UkuiSearch::ApplicationInfo();
    });
    return applicationInfo;
}
QString Utils::desktopFileFromPid(uint pid)
{
    QString desktopFile;
    getApplicationInfo()->tranPidToDesktopFp(pid, desktopFile);
    return desktopFile;
}

QString Utils::desktopFileFromWid(const QString &wid)
{
    QString desktopFile;
    getApplicationInfo()->tranWinIdToDesktopFilePath(wid, desktopFile);
    if(desktopFile.isEmpty()) {
        getApplicationInfo()->desktopFilePathFromName(WindowManager::appId(wid), desktopFile);
    }
    if(desktopFile.isEmpty()) {
        getApplicationInfo()->tranPidToDesktopFp(WindowManager::pid(wid),desktopFile);
    }
    return desktopFile;
}


