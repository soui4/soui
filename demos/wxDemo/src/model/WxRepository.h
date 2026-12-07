#pragma once
#include "WxModels.h"

// Static demo data source. Replacing this class with a database or network
// repository does not require changes in the view model or the UI layer.
class WxRepository
{
public:
    static void LoadSessions(std::vector<WxSession> &out);
    static void LoadContacts(std::vector<WxContactGroup> &out);
    static void LoadFavorites(std::vector<WxFavorite> &out);
    static void MakeDefaultMessages(WxSession &session);
};
