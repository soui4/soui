#pragma once
#include "WxModels.h"

class IWxViewModelListener
{
public:
    virtual ~IWxViewModelListener() {}
    virtual void OnSessionListChanged() {}
    virtual void OnCurrentSessionChanged() {}
    virtual void OnMessageListChanged() {}
    virtual void OnContactListChanged() {}
    virtual void OnContactSelectionChanged() {}
    virtual void OnFavoriteListChanged() {}
    virtual void OnFavoriteSelectionChanged() {}
    virtual void OnPageChanged(int) {}
};

// Holds all UI state. The window and adapters only read through this API and
// never mutate model objects directly.
class WxViewModel
{
public:
    enum Page
    {
        PageChat = 0,
        PageContacts = 1,
        PageFavorites = 2,
        PageSettings = 3,
    };

    WxViewModel();
    ~WxViewModel();

    void AddListener(IWxViewModelListener *listener);
    void RemoveListener(IWxViewModelListener *listener);

    int GetPage() const { return m_page; }
    void SetPage(int page);

    // Sessions
    int GetSessionCount() const;
    const WxSession *GetSessionAt(int pos) const;
    const WxSession *GetCurrentSession() const;
    void SetSessionSearch(const SStringW &keyword);
    void SelectSession(int pos);

    // Messages of current session
    int GetMessageCount() const;
    const WxMessage *GetMessageAt(int pos) const;
    void SendMessage(const SStringW &text);
    void AppendDemoMessage(const SStringW &text);

    // Contacts
    void SetContactSearch(const SStringW &keyword);
    int GetContactGroupCount() const;
    const WxContactGroup *GetContactGroupAt(int pos) const;
    void SelectContact(int group, int item);
    const WxContact *GetSelectedContact() const;

    // Favorites
    void SetFavoriteSearch(const SStringW &keyword);
    int GetFavoriteCount() const;
    const WxFavorite *GetFavoriteAt(int pos) const;
    void SelectFavorite(int pos);
    const WxFavorite *GetSelectedFavorite() const;

private:
    void RebuildSessions();
    void RebuildContacts();
    void RebuildFavorites();
    void NotifyPageChanged();
    WxSession *CurrentSession();

private:
    std::vector<WxSession> m_sessions;
    std::vector<int> m_sessionIndices;
    SStringW m_sessionKeyword;
    int m_currentSession;

    std::vector<WxContactGroup> m_contactGroups;
    std::vector<WxContactGroup> m_visibleGroups;
    SStringW m_contactKeyword;
    int m_selectedGroup;
    int m_selectedContact;

    std::vector<WxFavorite> m_favorites;
    std::vector<int> m_favoriteIndices;
    SStringW m_favoriteKeyword;
    int m_selectedFavorite;

    int m_page;
    std::vector<IWxViewModelListener *> m_listeners;
};
