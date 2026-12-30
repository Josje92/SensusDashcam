/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
namespace cam {
inline bool retrySocket(bool registered,int grant,unsigned attempts,int code,unsigned received,bool sessionStarted,int error){
 return registered&&(grant==1||grant==2)&&attempts<3&&code<=0&&received==0&&!sessionStarted&&(error==10013||error==10060);
}
}
