////////////////////////////////////////////////////////////////////////////////////////////
// Filename:     ui_editor.h
// Description:  engine's editor
// Created:      22.05.23
////////////////////////////////////////////////////////////////////////////////////////////
#pragma once



namespace Editor
{

//---------------------------------------------------------
// forward declaration (pointer use only)
//---------------------------------------------------------
class IFacadeEngineToUI;
class MainMenuBar;
class EditorPanels;
class UI_ModelImporter;

//---------------------------------------------------------
// class name: UI_Editor
//---------------------------------------------------------
class UI_Editor
{
public:
    UI_Editor(IFacadeEngineToUI* pFacadeEngineToUI);
    ~UI_Editor();

private:  // restrict a copying of this class instance
    UI_Editor(const UI_Editor& obj);
    UI_Editor& operator=(const UI_Editor& obj);

public:
    void Update(void);
    void Render(void);

    void RenderSceneViewport(void);
    void RenderAndHandleGizmo(const EntityID selectedEntt);

    //
    // editor history related stuff
    //
    void                CreateHistoryItem();
    void                FlushTempHistory();
    void                UndoLastEvent();


    void                ShowCursor(const bool state);
    bool                IsCursorVisible(void) const;

    bool                IsSceneWndHovered() const;

    void                SetSelectedEntt(const EntityID id);
    EntityID            GetSelectedEnttId(void) const;
    bool                IsAnyEnttSelected(void) const;

    // gizmo stuff
    bool                IsGizmoHovered    (void) const;
    void                UseSnapping       (const bool use);
    void                SetGizmoOperation (const int op);
    void                SetGizmoClicked   (const bool isClicked);
    void                ToggleCameraNoClip(void);
    bool                IsCameraNoClip    (void) const;

    // selected entt transformation
    void                SetSelectedEnttTransformMode(const eEnttTransformMode mode);
    eEnttTransformMode  GetSelectedEnttTransformMode(void) const;
    
    void                GetSelectedEnttOrigTransform(Vec3& pos, Vec4& rotQuat, float& scale);
    void                RestoreSelectedEnttOrigTransform();

    void                HandleSelectedEnttTransform   (const int mouseDX, const int mouseDY);
    Vec3                GetSelectedEnttTransformOffset(const int mouseDX, const int mouseDY);

    // editor's camera
    void                MoveEditorCameraForward(const bool bForward);
    void                MoveEditorCamera(const int mouseDX, const int mouseDY);
    void                RotateEditorCamera(const int mouseDX, const int mouseDY);

private:
    void                ShowWndModelImport();

private:
    MainMenuBar*        pMainMenuBar_ = nullptr;
    EditorPanels*       pPanels_ = nullptr;
    UI_ModelImporter*   pModelImporter_ = nullptr;
};

} // namespace

