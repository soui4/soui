#include "stdafx.h"
#include "WxRepository.h"

static void AddMsg(WxSession &s, WxMessageType type, const wchar_t *text)
{
    s.messages.push_back(WxMessage(type, text));
}

static WxSession MakeSession(const wchar_t *id, const wchar_t *name, const wchar_t *preview,
                             const wchar_t *time, int unread, BOOL pinned, int avatar)
{
    WxSession s;
    s.id = id;
    s.name = name;
    s.preview = preview;
    s.time = time;
    s.unread = unread;
    s.pinned = pinned;
    s.avatarIndex = avatar;
    return s;
}

void WxRepository::MakeDefaultMessages(WxSession &session)
{
    session.messages.clear();
    if (session.id == L"zhangwei")
    {
        AddMsg(session, WxMsgTime, L"今天 14:20");
        AddMsg(session, WxMsgIn, L"下午好，需求评审改到三点了");
        AddMsg(session, WxMsgOut, L"好的，我把会议链接发给大家");
        AddMsg(session, WxMsgIn, L"明天下午三点开会，别忘了带设计稿");
    }
    else
    {
        AddMsg(session, WxMsgTime, L"今天 10:00");
        AddMsg(session, WxMsgIn, session.preview);
    }
}

void WxRepository::LoadSessions(std::vector<WxSession> &out)
{
    out.clear();

    WxSession s;

    s = MakeSession(L"zhangwei", L"张伟", L"明天下午三点开会，别忘了", L"14:32", 2, TRUE, 0);
    MakeDefaultMessages(s);
    out.push_back(s);

    s = MakeSession(L"devgroup", L"产品研发群", L"李娜：设计稿已更新，请查收", L"14:10", 5, TRUE, 1);
    MakeDefaultMessages(s);
    out.push_back(s);

    s = MakeSession(L"filehelper", L"文件传输助手", L"会议纪要_v3.docx", L"11:26", 0, FALSE, 2);
    MakeDefaultMessages(s);
    out.push_back(s);

    s = MakeSession(L"lina", L"李娜", L"[图片]", L"10:58", 1, FALSE, 3);
    MakeDefaultMessages(s);
    out.push_back(s);

    s = MakeSession(L"wxteam", L"微信团队", L"新版功能上线通知", L"昨天", 0, FALSE, 4);
    MakeDefaultMessages(s);
    out.push_back(s);

    s = MakeSession(L"wangqiang", L"王强", L"收到，谢谢！", L"昨天", 0, FALSE, 5);
    MakeDefaultMessages(s);
    out.push_back(s);

    s = MakeSession(L"chenjing", L"陈静", L"周末一起去爬山吗？", L"星期一", 0, FALSE, 6);
    MakeDefaultMessages(s);
    out.push_back(s);

    s = MakeSession(L"subscriptions", L"订阅号消息", L"每日科技早报", L"星期一", 0, FALSE, 7);
    MakeDefaultMessages(s);
    out.push_back(s);
}

static WxContact MakeContact(const wchar_t *name, const wchar_t *wxid,
                             const wchar_t *region, const wchar_t *sign, int avatar)
{
    WxContact c;
    c.name = name;
    c.wxid = wxid;
    c.region = region;
    c.signature = sign;
    c.avatarIndex = avatar;
    return c;
}

void WxRepository::LoadContacts(std::vector<WxContactGroup> &out)
{
    out.clear();

    WxContactGroup g;
    g.title = L"新的朋友";
    g.items.push_back(MakeContact(L"新的朋友", L"wxid_newfriends", L"", L"等待验证消息", 2));
    out.push_back(g);

    g.items.clear();
    g.title = L"群聊";
    g.items.push_back(MakeContact(L"产品研发群", L"chatroom_dev", L"", L"8 位成员", 1));
    g.items.push_back(MakeContact(L"周末徒步", L"chatroom_hike", L"", L"12 位成员", 5));
    out.push_back(g);

    g.items.clear();
    g.title = L"联系人";
    g.items.push_back(MakeContact(L"张伟", L"zhangwei_2026", L"浙江 杭州", L"把复杂的事情做简单", 0));
    g.items.push_back(MakeContact(L"李娜", L"lina_design", L"上海", L"设计是细节的堆叠", 3));
    g.items.push_back(MakeContact(L"王强", L"wqiang", L"北京", L"在路上", 5));
    g.items.push_back(MakeContact(L"陈静", L"jingchen", L"广东 深圳", L"热爱生活", 6));
    out.push_back(g);
}

static WxFavorite MakeFavorite(const wchar_t *title, const wchar_t *source,
                               const wchar_t *time, const wchar_t *summary, int icon)
{
    WxFavorite f;
    f.title = title;
    f.source = source;
    f.time = time;
    f.summary = summary;
    f.iconIndex = icon;
    return f;
}

void WxRepository::LoadFavorites(std::vector<WxFavorite> &out)
{
    out.clear();
    out.push_back(MakeFavorite(L"SOUI4 SVG 资源实践", L"收藏于 聊天记录", L"今天 11:20",
        L"SVG 在 SOUI4 中是一等公民：imglist、imgframe 九宫格以及 DrawSVG 渲染原语共用一套矢量资源，可以完整替代多套分辨率 PNG。", 0));
    out.push_back(MakeFavorite(L"产品路线图 2026", L"张伟", L"昨天 17:05",
        L"第一季度：框架升级；第二季度：跨平台体验对齐；第三季度：主题与无障碍；第四季度：插件生态。", 1));
    out.push_back(MakeFavorite(L"设计与实现协作规范", L"李娜", L"星期三",
        L"设计稿使用 8pt 网格，状态覆盖 normal / hover / pressed / disabled，所有图标提供 1x 矢量源。", 5));
    out.push_back(MakeFavorite(L"https://www.workbuddy.cn", L"聊天中的链接", L"星期二",
        L"一个可以连接各类工具与知识的 AI 工作空间。", 2));
    out.push_back(MakeFavorite(L"会议录音 14:32", L"文件传输助手", L"星期一",
        L"需求评审录音，时长 42 分 18 秒。", 3));
    out.push_back(MakeFavorite(L"西湖徒步路线", L"陈静", L"上周",
        L"断桥残雪 - 白堤 - 孤山 - 苏堤，全程约 8 公里，预计 3 小时。", 4));
}
