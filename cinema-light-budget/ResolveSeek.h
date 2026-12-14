// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
#pragma once
#include "Scope.h"
#include <string>

namespace cinema {
// Resolve can omit the OFX timeline suite. Use its own local interpreter,
// without a shell, on explicit navigation only. No script files or server.
// Resolve 21 exposes the OFX effects and source offsets on timeline items.
// Only move the playhead if the frame maps to a unique position.
inline std::string resolveSeekScript(FrameNo frame, int rate) {
    return "local f,rate=" + std::to_string(frame) + "," + std::to_string(rate) + R"lua(
local r=bmd.scriptapp('Resolve')
if not r then return end
local p=r:GetProjectManager():GetCurrentProject()
if not p or p:IsRenderingInProgress() then return end
local t=p:GetCurrentTimeline()
if not t or math.floor(tonumber(t:GetSetting('timelineFrameRate'))+0.5)~=rate then return end
local target
for track=t:GetTrackCount('video'),1,-1 do
    for _,clip in ipairs(t:GetItemListInTrack('video',track) or {}) do
        for _,fx in ipairs(clip:GetEffects('ofx') or {}) do
            if fx:GetInfo().id=='Open FX/D-Cine/D-Cine Light Budget' and fx:GetIsEnabled() then
                local candidate=clip:GetStart()+f-clip:GetLeftOffset()
                if candidate>=clip:GetStart() and candidate<clip:GetEnd() then
                    if target and target~=candidate then return end
                    target=candidate
                end
            end
        end
    end
    if target then break end
end
if not target or target<t:GetStartFrame() or target>=t:GetEndFrame() then return end
local sep=':'
if tostring(t:GetSetting('timelineDropFrameTimecode'))=='1' then
    if rate~=30 and rate~=60 and rate~=120 then return end
    local drop=rate/15
    local ten=rate*600-drop*9
    local m=math.max(0,math.floor((target%ten-drop)/(rate*60-drop)))
    target=target+drop*(9*math.floor(target/ten)+m)
    sep=';'
end
local s=math.floor(target/rate)
local tc=string.format('%02d:%02d:%02d%s%02d',math.floor(s/3600)%24,math.floor(s/60)%60,s%60,sep,target%rate)
if t:SetCurrentTimecode(tc) then print('DCINE_SEEK_OK') end
)lua";
}
} // namespace cinema
