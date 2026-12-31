/**
 * @file       SSwitch.h
 * @brief      Definition of the SSwitch class.
 * @version    v1.0
 * @author     soui
 * @date       2014-07-08
 *
 * @copyright  Copyright (C) 2014-2050 SOUI Team
 *             All rights reserved.
 */

#ifndef _SWITCH_H_
#define _SWITCH_H_

#include <core/SWnd.h>
#include <valueAnimator/SValueAnimator.h>

SNSBEGIN

/**
 * @class SSwitch
 * @brief A switch control class derived from SWindow.
 *
 * This class represents a switch control that can be toggled between two states.
 */
class SSwitch
    : public SWindow
    , protected IAnimatorListener
    , public IAnimatorUpdateListener {
    DEF_SOBJECT(SWindow, L"switch")

  public:
    /**
     * @brief Constructor for SSwitch.
     */
    SSwitch();

    /**
     * @brief Destructor for SSwitch.
     */
    ~SSwitch();

  protected:
    /**
     * @brief Handles the start of an animation.
     * @param pAnimator Pointer to the animator.
     */
    STDMETHOD_(void, onAnimationStart)(THIS_ IValueAnimator *pAnimator) override
    {
    }

    /**
     * @brief Handles the end of an animation.
     * @param pAnimator Pointer to the animator.
     */
    STDMETHOD_(void, onAnimationEnd)(THIS_ IValueAnimator *pAnimator) override;

    /**
     * @brief Handles the repetition of an animation.
     * @param pAnimator Pointer to the animator.
     */
    STDMETHOD_(void, onAnimationRepeat)(THIS_ IValueAnimator *pAnimator) override
    {
    }

    /**
     * @brief Handles the update of an animation.
     * @param pAnimator Pointer to the animator.
     */
    STDMETHOD_(void, onAnimationUpdate)(THIS_ IValueAnimator *pAnimator) override;

  protected: /**< SWindow's virtual functions */
    /**
     * @brief Calculates the desired size of the control.
     * @param psz Pointer to the SIZE structure to receive the desired size.
     * @param nParentWid Width of the parent window.
     * @param nParentHei Height of the parent window.
     */
    STDMETHOD_(void, GetDesiredSize)(THIS_ SIZE *psz, int nParentWid, int nParentHei) OVERRIDE;

    /**
     * @brief Determines whether the control needs to be redrawn when its state changes.
     * @return TRUE if the control needs to be redrawn, otherwise FALSE.
     */
    BOOL NeedRedrawWhenStateChange() override
    {
        return TRUE;
    }

    void OnScaleChanged(int scale) override;

    /**
     * @brief Cancels an active drag when capture is taken away.
     */
    BOOL CancelCaptureMode(int reason) override;

    /**
     * @brief Stops animations when the control moves to another container.
     */
    void OnContainerChanged(ISwndContainer *pOldContainer, ISwndContainer *pNewContainer) override;

  protected: /**< Message handling, similar to WTL and MFC */
    /**
     * @brief Handles the paint event.
     * @param pRT Pointer to the render target.
     */
    void OnPaint(IRenderTarget *pRT);

    /**
     * @brief Handles the left mouse button down event and starts a drag.
     */
    void OnLButtonDown(UINT nFlags, CPoint point);

    /**
     * @brief Handles mouse movement while the thumb is being dragged.
     */
    void OnMouseMove(UINT nFlags, CPoint point);

    /**
     * @brief Handles the left mouse button up event and finishes or toggles.
     * @param nFlags Flags associated with the mouse event.
     * @param point The position of the mouse cursor.
     */
    void OnLButtonUp(UINT nFlags, CPoint point);

    /**
     * @brief Handles the mouse hover event and starts the thumb grow animation.
     */
    void OnMouseHover(UINT nFlags, CPoint ptPos);

    /**
     * @brief Handles the mouse leave event and starts the thumb shrink animation.
     */
    void OnMouseLeave();

    /**
     * @brief Stops animators owned by the control during destruction.
     */
    void OnDestroy();

    /**
     * @brief Handles the timer used to defer a queued toggle to the next frame.
     */
    void OnTimer(char cTimerID);

    /**
     * @brief Handles the key down event.
     * @param nChar The virtual-key code of the key.
     * @param nRepCnt The repeat count for the key.
     * @param nFlags Flags indicating the key state.
     */
    void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);

    /** SOUI control message map */
    SOUI_MSG_MAP_BEGIN()
        MSG_WM_PAINT_EX(OnPaint)      /**< Window paint message. */
        MSG_WM_LBUTTONDOWN(OnLButtonDown) /**< Left mouse button down message. */
        MSG_WM_LBUTTONDBLCLK(OnLButtonDown) /**< Treat double click as a fresh press. */
        MSG_WM_MOUSEMOVE(OnMouseMove) /**< Mouse move message. */
        MSG_WM_LBUTTONUP(OnLButtonUp) /**< Left mouse button up message. */
        MSG_WM_MOUSEHOVER(OnMouseHover) /**< Mouse hover message. */
        MSG_WM_MOUSELEAVE(OnMouseLeave) /**< Mouse leave message. */
        MSG_WM_DESTROY(OnDestroy)     /**< Window destroy message. */
        MSG_WM_TIMER_EX(OnTimer)      /**< Deferred queued toggle timer. */
        MSG_WM_KEYDOWN(OnKeyDown)     /**< Key down message. */
    SOUI_MSG_MAP_END()

    SAutoRefPtr<ISkinObj> m_pSkin;      /**< Skin object for the switch. */
    SAutoRefPtr<ISkinObj> m_pSkinForce; /**< Skin object for the forced state. */

    /**
     * @brief Handles the 'animator' attribute.
     * @param value The attribute value.
     * @param bLoading Flag indicating if the attribute is being loaded.
     * @return Result of the attribute handling.
     */
    HRESULT OnAttrAnimator(const SStringW &value, BOOL bLoading);

    /**
     * @brief Handles the 'checked' attribute.
     * @param strValue The attribute value.
     * @param bLoading Flag indicating if the attribute is being loaded.
     * @return Result of the attribute handling.
     */
    HRESULT OnAttrCheck(const SStringW &strValue, BOOL bLoading);

    SOUI_ATTRS_BEGIN()
        ATTR_SKIN(L"skin", m_pSkin, TRUE)                                /**< Skin object for the switch. */
        ATTR_SKIN(L"skinforce", m_pSkinForce, TRUE)                      /**< Skin object for the forced state. */
        ATTR_CUSTOM(L"animator", OnAttrAnimator)                         /**< Custom animator attribute. */
        ATTR_CUSTOM(L"checked", OnAttrCheck)                             /**< Custom checked attribute. */
        ATTR_FLOAT(L"hoverScale", m_fHoverScale, FALSE)                  /**< Thumb scale at full hover. */
        ATTR_BOOL(L"trackStates", m_bTrackStates, FALSE)                 /**< Whether the track skin supplies state frames. */
        ATTR_COLOR(L"thumbColor", m_crThumbColor, TRUE)                  /**< Unchecked thumb colour for overscroll clipping. */
        ATTR_COLOR(L"thumbCheckedColor", m_crThumbCheckedColor, TRUE)    /**< Checked thumb colour for overscroll clipping. */
        ATTR_CHAIN_PTR_PREFIX(m_animator, 0, SAttrChainPrefix::ANIMATOR) /**< Chain attributes to animator. */
    SOUI_ATTRS_END()

  private:
    /**
     * @brief Starts a toggle animation; while one is running, queues at most one
     *        extra toggle to run right after it (mouse and keyboard share this).
     */
    void DoToggle();

    /**
     * @brief Animates the thumb from a given visual fraction to a checked state.
     */
    void StartToggle(float fFrom, BOOL bToChecked);

    /**
     * @brief Starts the short colour fade used while a toggle slide runs.
     */
    void StartColorTransition(BOOL bFromChecked, BOOL bToChecked, BOOL bFromPressed);

    /**
     * @brief Starts or reverses the eased hover grow animation.
     */
    void StartHoverAnimation(float fTarget);

    /**
     * @brief Starts or reverses the pressed pill width animation.
     */
    void StartPressAnimation(float fTarget);

    /**
     * @brief Cancels the pressed pill width state immediately.
     */
    void ResetPressAnimation();

    /**
     * @brief Draws the track, including hover/pressed/checked colour transitions.
     */
    void DrawTrack(IRenderTarget *pRT, const CRect &rcWnd, DWORD dwState);

    /**
     * @brief Draws one checked colour of the track with hover blending.
     */
    void DrawTrackSingle(IRenderTarget *pRT, const CRect &rcWnd, BOOL bChecked, DWORD dwState);

    /**
     * @brief Draws a specific track skin state with alpha.
     */
    void DrawTrackState(IRenderTarget *pRT, const CRect &rcWnd, DWORD dwState, BYTE byAlpha);

    /**
     * @brief Draws the thumb, including its faster colour transition.
     */
    void DrawThumb(IRenderTarget *pRT, const CRect &rcWnd, const CRect &rcDst, DWORD dwState);

    /**
     * @brief Draws the smoothly clipped thumb when dragged past a track edge.
     */
    BOOL DrawOverscrollThumb(IRenderTarget *pRT, const CRect &rcWnd, const CRect &rcDst, float fFraction, DWORD dwState);

    /**
     * @brief Draws one checked colour of the thumb with the current hover/capsule geometry.
     */
    void DrawThumbByChecked(IRenderTarget *pRT, const CRect &rcDst, DWORD dwState, BOOL bChecked, BYTE byAlpha);

    /**
     * @brief Whether a checked-colour transition is running during a slide.
     */
    BOOL IsColorChangeActive() const;

    /**
     * @brief Returns the colour transition weight in [0, 1].
     */
    float GetColorWeight() const;

    /**
     * @brief Returns the eased hover grow progress in [0, 1].
     */
    float GetHoverFraction() const;

    /**
     * @brief Returns the current thumb travel fraction in [0, 1].
     */
    float GetThumbFraction() const;

    /**
     * @brief Maps a pointer position to a clamped thumb travel fraction.
     */
    float CalculateDragFraction(CPoint pt) const;

    COLORREF m_crThumbColor;                     /**< Unchecked thumb colour for overscroll clipping. */
    COLORREF m_crThumbCheckedColor;              /**< Checked thumb colour for overscroll clipping. */
    SAutoRefPtr<IValueAnimator> m_animator;      /**< Animator for the switch slide. */
    SAutoRefPtr<SFloatAnimator> m_hoverAnimator; /**< Eased thumb hover animator. */
    SAutoRefPtr<SFloatAnimator> m_colorAnimator; /**< Faster checked-colour fade animator. */
    SAutoRefPtr<SFloatAnimator> m_pressAnimator; /**< Pressed pill width animator. */
    float m_fHoverScale;                         /**< Relative thumb scale at full hover (1 = unchanged). */
    float m_fHoverProgress;                      /**< Current eased hover progress in [0, 1]. */
    float m_fHoverTarget;                        /**< Target hover progress (0 or 1). */
    float m_fColorProgress;                      /**< Current checked-colour fade progress in [0, 1]. */
    float m_fPressProgress;                      /**< Current pressed width progress in [0, 1]. */
    float m_fPressTarget;                        /**< Target pressed width progress (0 or 1). */
    float m_fToggleFrom;                         /**< Toggle slide start travel fraction. */
    float m_fToggleTo;                           /**< Toggle slide end travel fraction (0 or 1). */
    float m_fDragFraction;                       /**< Current drag travel fraction. */
    CPoint m_ptDragStart;                        /**< Pointer position when dragging started. */
    int m_nDragOffset;                           /**< Pointer offset from the thumb center during drag. */
    BOOL m_bTrackStates;                         /**< Whether optional track state frames are used. */
    BOOL m_bTogglePressed;                       /**< Keep the pressed capsule shape while the thumb slides. */
    BOOL m_bColorFromPressed;                    /**< Start the colour fade from the pressed appearance. */
    BOOL m_bDragging;                            /**< Whether a drag interaction is active. */
    BOOL m_bDragMoved;                           /**< Whether the drag exceeded the click threshold. */
    BOOL m_bPendingToggle;                       /**< 动画期间最多积压一次 toggle 事件。 */
};

SNSEND

#endif /**< _SWITCH_H_ */