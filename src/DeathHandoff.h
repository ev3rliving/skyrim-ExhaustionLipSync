#pragma once
// ClaimMouth drops AudioUtil's actor lip entry without fading/zeroing the face.
// Do this BEFORE stopping audio: a normal stop can leave a fading lip entry.
// This short claim also blocks queued starts. Dead-player guards prevent new
// adapter lines after expiry; no persistent claim can strand a revived player.
template<class API, class Actor>
void HandOffDeathMouth(API& api, Actor* actor, const char* owner)
{
    api.claim(actor,5.0F,owner);
    api.stopChannel(owner);
}
