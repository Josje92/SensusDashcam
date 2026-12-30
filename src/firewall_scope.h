/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
namespace fwscope {
static const unsigned camera=0xc0a801feu;
static constexpr bool allowed(unsigned ip,unsigned port,unsigned protocol,bool ownApp){
    return ownApp && ip==camera && protocol==6 && (port==80 || port==554);
}
}
