// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "frontend.h"
#include "pc_frame.h"
bool video_draw(SDL_Renderer *renderer, const PcPicture *picture);
void video_close(void);
