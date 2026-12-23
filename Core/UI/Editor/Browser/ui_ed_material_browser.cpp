// =================================================================================
// Filename:    ui_ed_material_browser.cpp
//
// Created:     28.04.2025 by DimaSkup
// =================================================================================
#include <CoreCommon/pch.h>
#include "ui_ed_material_browser.h"
#include "ui_ed_r_states_controller.h"
#include <UICommon/ui_ed_material_data.h>
#include <UICommon/ui_ed_state.h>
#include <UICommon/IFacadeEngineToUI.h>
#include <win_file_dialog.h>               // for using OS dialog window to load file from a file
#include <imgui.h>
#include <imgui_internal.h>

#pragma warning (disable : 4996)


namespace Editor
{

//---------------------------------------------------------
// Desc:  render a browser (window) of loaded materials
//---------------------------------------------------------
void UIMaterialsBrowser::Render()
{
    const ImVec2 wndSz = { 0, layoutOuterPadding_ + numLayoutRows_ * (layoutItemSizeY_ + layoutItemSpacing_) };
    ImGui::SetNextWindowContentSize(wndSz);

    // ------------------------------------------

    const float textLineHeight = ImGui::GetTextLineHeightWithSpacing();
    const float availWidth = ImGui::GetContentRegionAvail().x;

    RenderDebugInfo((int)availWidth);

    if (ImGui::BeginChild("MaterialAssets", ImVec2(0,0), ImGuiChildFlags_None, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground))
    {
        const ImGuiIO& io = ImGui::GetIO();
        const bool bResizing = IsWndResized();
        const bool bScrolling = (io.MouseWheel != 0.0f);

        // setup a start position for icons rendering
        ImVec2 startPos = ImGui::GetCursorScreenPos();
        ImVec2 padding = { layoutOuterPadding_, layoutOuterPadding_ };

        startPos += padding;
        ImGui::SetCursorScreenPos(startPos);

        constexpr float offsetFromDbgInfo = 3;
        startPos.y += (textLineHeight + offsetFromDbgInfo);


        // if we somehow changed the layout (scrolled, zoomed, changed window width/height)
        if ((prevAvailWidth_ != availWidth) || g_EditorState.bNeedUpdateMatBrowserIcons ||
            bScrolling || bResizing)
        {
            UpdateLayout(availWidth);
        }

        // render icons:
        DrawMaterialIcons(startPos.x, startPos.y);

        if (showIconContextMenu_)
            ShowMaterialContextMenu();

        if (showMaterialEditorWnd_)
            RenderSelectedMatEditor();

        if (showMaterialDeleteWnd_)
            RenderDeleteWnd();

        // zooming: Ctrl + mouse wheel
        if (ImGui::IsKeyDown(ImGuiMod_Ctrl) && bScrolling)
            ComputeZooming(startPos.x, startPos.y, availWidth);

    }
    // Submit a 0x0 item to "claim" this space and extend the window boundaries (ImGui shit stuff)
    ImGui::Dummy(ImVec2(0, 0));

    ImGui::EndChild();
}

//---------------------------------------------------------
// 1. update icons sizes
// 2. reinit icons frame buffers to render into
// 3. render materials into updated frame buffers
//---------------------------------------------------------
void UIMaterialsBrowser::UpdateLayout(const float availWidth)
{
    numItems_ = (int)g_pFacade->GetNumMaterials() - 1;   // don't count the "invalid" material by ID == 0
    assert(numItems_ > 0);

    UpdateLayoutSizes(availWidth);
    prevAvailWidth_ = (int)availWidth;
    g_EditorState.bNeedUpdateMatBrowserIcons = false;

    numVisibleItems_ = CalcNumVisibleItems();
    assert(numVisibleItems_ > 0 && numVisibleItems_ <= numItems_);

    // re-init and re-render materials icons since we have some change
    g_pFacade->InitMaterialsIcons(numVisibleItems_+1, ToVec2i({ iconSize_, iconSize_ }));
    g_pFacade->RenderMaterialsIcons(minItemIdx_, maxItemIdx_);
}

//---------------------------------------------------------
// when we did some manipulations over the browser's window (resized, zoomed)
// we need to update the icons size and all the related stuff
//---------------------------------------------------------
void UIMaterialsBrowser::UpdateLayoutSizes(float availWidth)
{
    layoutItemSpacing_ = (float)iconSpacing_;

    // when not stretching: allow extending into right-most spacing
    if (stretchSpacing_ == false)
        availWidth += floorf(layoutItemSpacing_ * 0.5f);

    layoutItemSizeX_ = floorf(iconSize_);
    layoutItemSizeY_ = layoutItemSizeX_;

    // calc how many icons rows and columns will we have
    numLayoutColumns_ = max((int)(availWidth / (layoutItemSizeX_ + layoutItemSpacing_)), 1);
    numLayoutRows_   = (numItems_ + numLayoutColumns_ - 1) / numLayoutColumns_;

    // when stretching: allocate remaining spacing to more spacing. Round before division, so itemSpacing may be non-integer
    if (stretchSpacing_ && (numLayoutColumns_ > 1))
        layoutItemSpacing_ = floorf(availWidth - layoutItemSizeX_ * numLayoutColumns_) / numLayoutColumns_;

    layoutItemStepX_         = layoutItemSizeX_ + layoutItemSpacing_;
    layoutItemStepY_         = layoutItemSizeY_ + layoutItemSpacing_;
    layoutSelectableSpacing_ = max(floorf(layoutItemSpacing_) - iconHitSpacing_, 0.0f);
    layoutOuterPadding_      = floorf(layoutItemSpacing_ * 0.5f);
}

//---------------------------------------------------------
// Desc:   print some debug info in the upper side of the material browser
//---------------------------------------------------------
void UIMaterialsBrowser::RenderDebugInfo(const int availWidth)
{
    ImGui::Text("ID: %d; ", matData_.matId);
    ImGui::SameLine();
    ImGui::Text("Name: %s", g_pFacade->GetMaterialNameById(matData_.matId));
    ImGui::SameLine();
    ImGui::Text("selected idx: %d; ", selectedMaterialIdx_);
    ImGui::SameLine();

    ImGui::Text("num items: %d; ", numItems_);
    ImGui::SameLine();

    ImGui::Text("avail width: %d; ", availWidth);
    ImGui::SameLine();

    ImGui::Text("rows: %d; ", numLayoutRows_);
    ImGui::SameLine();

    ImGui::Text("columns: %d; ", numLayoutColumns_);
    ImGui::SameLine();

    ImGui::Text("spacing: %f", layoutItemSpacing_);
}

//---------------------------------------------------------
// Desc:  draw a grid of icons where each icon represents some material
// Args:  - startPos:  a window (children) start position (upper left)
//---------------------------------------------------------
void UIMaterialsBrowser::DrawMaterialIcons(const float startPosX, const float startPosY)
{
    // push specific colors
    ImGui::PushStyleColor(ImGuiCol_Header, { 1,1,1,1 });
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, { 1,1,1,1 });
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, { 1,1,1,1 });

    const int     numCols = numLayoutColumns_;
    const ImVec2 itemSize = { layoutItemSizeX_, layoutItemSizeY_ };
    const ImVec2 iconSize = { iconSize_, iconSize_ };

    ImGuiListClipper clipper;
    clipper.Begin(numLayoutRows_, layoutItemStepY_);

    while (clipper.Step())
    {
        for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
        {
            // compute min/max idxs for the current line of icons
            const int itemMinIdx = row * numCols;
            const int itemMaxIdx = min(itemMinIdx + numCols, numItems_);

            if (itemMaxIdx < minItemIdx_)
                continue;

            // render a row of icons
            for (int itemIdx = itemMinIdx; itemIdx < itemMaxIdx; ++itemIdx)
            {
                // hacky shit to prevent crash
                const int matIconIdxToRender = itemIdx - minItemIdx_ + 1;
                //if (matIconIdxToRender < 0 || matIconIdxToRender >= numVisibleItems_)
                //    continue;

                // position of the current item
                const float itemOffsetX = (itemIdx % numCols) * layoutItemStepX_;
                const float itemOffsetY = row * layoutItemStepY_;
                const ImVec2    iconPos = { startPosX + itemOffsetX, startPosY + itemOffsetY };

                ImGui::SetCursorScreenPos(iconPos);
                ImGui::SetNextItemSelectionUserData(itemIdx);

                // do we see the current icon?
                if (!ImGui::IsRectVisible(itemSize))
                {
                    continue;
                }


                //-------------------------------
                // make icon to be selectable
                //-------------------------------

                // +1 because at index 0 we have "invalid" material, so skip it
                const int matIdx = itemIdx + 1;

                char label[32]{ '\0' };
                const bool bSelected = (matIdx == selectedMaterialIdx_);
                snprintf(label, sizeof(label), "##material_item %d", itemIdx);

                // select a material when click LMB on some icon
                if (ImGui::Selectable(label, bSelected, ImGuiSelectableFlags_SelectOnClick, itemSize))
                {
                    GetMaterialDataByIdx(matIdx);
                }

                // select a material when click RMB on some icon and open context menu
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_RectOnly) && (ImGui::IsMouseClicked(ImGuiMouseButton_Right) || ImGui::IsMouseClicked(ImGuiMouseButton_Left)))
                {
                    GetMaterialDataByIdx(matIdx);
                    showIconContextMenu_ = true;
                    printf("pick item: %d\n", itemIdx);
                }

                //-------------------------------
                // render icon
                //-------------------------------
                ImGui::PushID(itemIdx);

                // draw background (so we will have a border around the icon)
                ImVec2 boxMin = { iconPos.x - 1, iconPos.y - 1 };
                ImVec2 boxMax = { boxMin.x + itemSize.x + 2, boxMin.y + itemSize.y + 2 };
                const ImU32 bgColor = ImGui::GetColorU32({ 0,0,0,1 });

                ImGui::GetWindowDrawList()->AddRectFilled(boxMin, boxMax, bgColor);
               
                // draw a material preview (icon)
                ImGui::SetCursorScreenPos(iconPos);
                SRV* pIconImage = g_pFacade->GetMaterialIconImageByIdx(matIconIdxToRender);
                ImGui::Image((ImTextureID)pIconImage, iconSize);

                //-------------------------------
                // draw a label (just index)
                //-------------------------------
                boxMin     = { iconPos.x - 1, iconPos.y - 1 };
                boxMax     = boxMin + itemSize + ImVec2(2, 2);
                const ImVec2 labelPos   = ImVec2(boxMin.x, boxMax.y - ImGui::GetFontSize());
                const ImU32  labelColor = ImGui::GetColorU32(ImGuiCol_Text);
                snprintf(label, sizeof(label), "%d", itemIdx);

                ImGui::GetWindowDrawList()->AddText(labelPos, labelColor, label);

                ImGui::PopID();

            } // for elems in row
        } // for 
    } // while

    clipper.End();
    ImGui::PopStyleColor(3);
}

//---------------------------------------------------------
// calculate the number of icons which are actually visible
//---------------------------------------------------------
int UIMaterialsBrowser::CalcNumVisibleItems()
{
    int visItems = 0;
    const int numMaterials = (int)g_pFacade->GetNumMaterials();

    ImGuiListClipper clipper;
    clipper.Begin(numLayoutRows_, layoutItemStepY_);

    minItemIdx_ = INT_MAX;
    maxItemIdx_ = INT_MIN;

    while (clipper.Step())
    {
        for (int lineIdx = clipper.DisplayStart; lineIdx < clipper.DisplayEnd; ++lineIdx)
        {
            // compute min/max idxs for the current line of icons
            const int itemMinIdx = lineIdx * numLayoutColumns_;
            const int itemMaxIdx = itemMinIdx + numLayoutColumns_;

            if (itemMinIdx < minItemIdx_)
                minItemIdx_ = itemMinIdx;
            
            if (itemMaxIdx > maxItemIdx_)
                maxItemIdx_ = itemMaxIdx;

            visItems += (maxItemIdx_ - minItemIdx_);
        }

        printf("start row: %d,   end row: %d\n", clipper.DisplayStart, clipper.DisplayEnd);
    }

    maxItemIdx_ = min(maxItemIdx_, numMaterials - 1);
    visItems = maxItemIdx_ - minItemIdx_;

    printf("----------------------\n\n");

    clipper.End();

    return visItems;
}

//---------------------------------------------------------
// Desc:   load data of the material by index
//---------------------------------------------------------
void UIMaterialsBrowser::GetMaterialDataByIdx(const int matIdx)
{
    const MaterialID matId = g_pFacade->GetMaterialIdByIdx(matIdx);

    if (matId == INVALID_MAT_ID)
    {
        LogErr(LOG, "can't get material id by index: %d", matIdx);
        return;
    }

    matData_.matId      = matId;
    selectedMaterialIdx_ = matIdx;                     // update index so the icon of this material will be shown as selected
    //materialWasChanged_ = true;                       // material was changed since the prev frame

    // gather textures
    g_pFacade->GetMaterialTexIds(matId, matData_.textureIDs);

    // gather render states
    matData_.currRsId  = g_pFacade->GetMaterialRenderStateId(matId, RND_STATES_RASTER);
    matData_.currBsId  = g_pFacade->GetMaterialRenderStateId(matId, RND_STATES_BLEND);
    matData_.currDssId = g_pFacade->GetMaterialRenderStateId(matId, RND_STATES_DEPTH_STENCIL);
}

//---------------------------------------------------------
// Desc:  if we zoom in/out (Ctrl+mouse_wheel when over the material browser),
//        we need to recompute icons sizes and related stuff
//---------------------------------------------------------
void UIMaterialsBrowser::ComputeZooming(
    const float startPosX,
    const float startPosY,
    const float availWidth)
{

    if (ImGui::IsWindowAppearing())
        zoomWheelAccum_ = 0.0f;

    if (!ImGui::IsWindowHovered())
        return;

    if (ImGui::IsAnyItemActive())
        return;

    //------------------------------

    ImGuiIO& io = ImGui::GetIO();
    zoomWheelAccum_ += io.MouseWheel;

    if (fabsf(zoomWheelAccum_) < 1.0f)
        return;

    // calculate hovered item index from mouse location
    const ImVec2 spacing(layoutItemSpacing_, layoutItemSpacing_);
    const ImVec2 startPos(startPosX, startPosY);
    const ImVec2 itemStep(layoutItemStepX_, layoutItemStepY_);

    const ImVec2 hoveredItemNum = (io.MousePos - startPos + spacing * 0.5f) / itemStep;
    const int    hoveredItemIdx = ((int)hoveredItemNum.y * numLayoutColumns_) + (int)hoveredItemNum.x;

    // zoom
    iconSize_ *= powf(1.1f, zoomWheelAccum_);
    iconSize_ = std::clamp(iconSize_, 16.0f, 512.0f);
    zoomWheelAccum_ -= (int)zoomWheelAccum_;

    g_EditorState.bNeedUpdateMatBrowserIcons = true;

    UpdateLayoutSizes(availWidth);

    // manipulate scroll to that we will land at the same Y location of currently hovered item
    // - calculate next frame position of item under mouse
    // - set new scroll position to be used in next ImGui::BeginChild() call
    float hoveredItemRelPosY = ((float)(hoveredItemIdx / numLayoutColumns_) + fmodf(hoveredItemNum.y, 1.0f)) * itemStep.y;
    hoveredItemRelPosY += ImGui::GetStyle().WindowPadding.y;

    float mouseLocalY = io.MousePos.y - ImGui::GetWindowPos().y;
    ImGui::SetScrollY(hoveredItemRelPosY - mouseLocalY);
}

//---------------------------------------------------------
// Desc:   show a window which is used to edit a chosen material
//---------------------------------------------------------
void UIMaterialsBrowser::RenderSelectedMatEditor()
{
    if (ImGui::Begin("Material editor", &showMaterialEditorWnd_, ImGuiWindowFlags_NoScrollbar))
    {
        const ImVec2 wndPos      = ImGui::GetWindowPos();
        const ImVec2 availReg    = ImGui::GetContentRegionAvail();
        const ImVec2 padding     = { 20.0f, 40.0f };

        const ImVec2 wndSizeUp   = { availReg.x - padding.x, availReg.y * 0.33f };
        const ImVec2 wndSizeDown = { availReg.x - padding.x, availReg.y * 0.66f };

        const ImVec2 wndPosUp    = wndPos + padding;
        const ImVec2 wndPosDown  = wndPos + padding + ImVec2(0, wndSizeUp.y + padding.y);


        // render material preview (model + material)
        ImGui::SetNextWindowPos(wndPosUp);

        if (ImGui::BeginChild("Material preview", wndSizeUp))
            RenderMatPreview();
        ImGui::EndChild();


        // render material properties fields 
        ImGui::SetNextWindowPos(wndPosDown);

        if (ImGui::BeginChild("Material props", wndSizeDown))
            RenderMatPropsFields();
        ImGui::EndChild();
    }
    ImGui::End();
}

//---------------------------------------------------------
// Desc:   in editor window of a single material we render some shape to visualize
//         this material (it can be sphere/cube/teapot/etc. with this material)
//---------------------------------------------------------
void UIMaterialsBrowser::RenderMatPreview()
{
    const MaterialID matId = matData_.matId;
    const char*    matName = g_pFacade->GetMaterialNameById(matId);

    const ImVec2 wndPos    = ImGui::GetItemRectMin();
    const ImVec2 availReg  = ImGui::GetContentRegionAvail();
    const int    iIconSize = (int)(availReg.y * 0.85f);
    const float  fIconSize = (float)iIconSize;


    if (!g_pFacade->InitMaterialPreviewImage({ iIconSize, iIconSize }))
    {
        LogErr(LOG, "can't init a material '%s' preview", matName);
        return;
    }

    ImGui::Text("ID: %d    Name: %s", matId, matName);
    ImGui::Separator();

    // rotate material preview (sphere/box)
    materialSphereRotationY_ += (g_pFacade->GetDeltaTime() * rotateMaterialBigIcon_);

    // render material image
    g_pFacade->RenderMaterialPreview(matId, materialSphereRotationY_);
    const ImVec2 imgSize = { fIconSize, fIconSize };
    const SRV* pMatPreview = g_pFacade->GetMaterialPreviewImage();
    ImGui::Image((ImTextureID)pMatPreview, imgSize);

    // manually rotate material preview (sphere/box)
    if (ImGui::IsItemHovered() && ImGui::IsMouseDown(ImGuiMouseButton_Left))
    {
        ImGuiIO& io = ImGui::GetIO();
        materialSphereRotationY_ += (io.MouseDelta.x * g_pFacade->GetDeltaTime());
    }
}

//---------------------------------------------------------
// Desc:   draw fields for editing material properties
//---------------------------------------------------------
void UIMaterialsBrowser::RenderMatPropsFields()
{
    ImGui::Checkbox("Rotate preview", &rotateMaterialBigIcon_);

    ImGuiColorEditFlags flags = ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel;
    bool matColorChanged = false;

    ImGui::Text("Ambient color ............................");
    ImGui::SameLine();
    matColorChanged |= ImGui::ColorEdit4("Ambient", matData_.ambient.xyzw, flags);

    ImGui::Text("Diffuse color ..............................");
    ImGui::SameLine();
    matColorChanged |= ImGui::ColorEdit4("Diffuse", matData_.diffuse.xyzw, flags);

    ImGui::Text("Specular color ...........................");
    ImGui::SameLine();
    matColorChanged |= ImGui::ColorEdit4("Specular", matData_.specular.xyzw, flags);

    ImGui::Text("Reflect color ..............................");
    ImGui::SameLine();
    matColorChanged |= ImGui::ColorEdit4("Reflect", matData_.reflect.xyzw, flags);

    ImGui::Text("Glossiness");
    ImGui::SameLine();
    matColorChanged |= ImGui::DragFloat("##glossiness", &matData_.specular.w, 0.1f, 0.0f, 256.0f);

    if (matColorChanged)
    {
        const MaterialID terrainMatId = g_pFacade->GetMaterialIdByName("terrain_mat");

        // if we want change terrain's material
        if (matData_.matId == terrainMatId)
        {
            g_pFacade->SetTerrainMaterialColors(
                terrainMatId,
                matData_.ambient,
                matData_.diffuse,
                matData_.specular,
                matData_.reflect);
        }

        else
            g_pFacade->SetMaterialColorData(
                matData_.matId,
                matData_.ambient,
                matData_.diffuse,
                matData_.specular,
                matData_.reflect);
    }
    ImGui::Separator();


    // render selectors for choosing/modifying render state params of material
    if (ImGui::TreeNode("Setup render state"))
    {
        UIRenderStatesController rStatesControl;
        const MaterialID matId = matData_.matId;

        if (rStatesControl.DrawRasterStatesSelectors(matData_.currRsId, matId))
        {
            matData_.currRsId = g_pFacade->GetMaterialRenderStateId(matId, RND_STATES_RASTER);
        }

        if (rStatesControl.DrawBlendStatesSelectors(matData_.currBsId, matId))
        {
            matData_.currBsId = g_pFacade->GetMaterialRenderStateId(matId, RND_STATES_BLEND);
        }

        if (rStatesControl.DrawDepthStencilStatesSelectors(matData_.currDssId, matId))
        {
            matData_.currDssId = g_pFacade->GetMaterialRenderStateId(matId, RND_STATES_DEPTH_STENCIL);
        }

        ImGui::TreePop();
    }

    DrawShadersSelectors();
    DrawRelatedTextures();


    // apply changes (if we have any)
    if (ImGui::Button("Apply", ImVec2(120, 0)))
    {
        g_EditorState.bNeedUpdateMatBrowserIcons = true;
        showMaterialEditorWnd_ = false;
    }
    if (ImGui::Button("Cancel", ImVec2(120, 0)))
    {
        // TODO: reset fields

        showMaterialEditorWnd_ = false;
    }
}

//---------------------------------------------------------
// show a modal window which is used to delete a material
//---------------------------------------------------------
void UIMaterialsBrowser::RenderDeleteWnd()
{
    ImGui::OpenPopup("Delete?");

    // always center this window when appearing
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Delete?", NULL, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("Do you really want to delete currenly selected material?");
        ImGui::Text("ID:   %" PRIu32, matData_.matId);
        ImGui::Text("Name: %s", g_pFacade->GetMaterialNameById(matData_.matId));
        ImGui::Separator();

        if (ImGui::Button("OK", ImVec2(120, 0)))
        {
            // TODO: actually remove this material from the materials manager
            // TODO: update materials icons after deleting this one

            showMaterialDeleteWnd_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(120, 0)))
        {
            showMaterialDeleteWnd_ = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}


//---------------------------------------------------------
// Desc:   1. render a list of available shaders
//         2. if we clicked on some shader in the list,
//            we set another shader for selected material
//---------------------------------------------------------
void UIMaterialsBrowser::DrawShadersSelectors()
{
    if (ImGui::TreeNode("Select shader"))
    {
        const cvector<ShaderID>*   shadersIds   = g_pFacade->GetAllShadersIds();
        const cvector<ShaderName>* shadersNames = g_pFacade->GetAllShadersNames();

        assert(shadersIds);
        assert(shadersNames);

        // render shaders list
        for (index idx = 0; idx < shadersIds->size(); ++idx)
        {
            const ShaderID shaderId = (*shadersIds)[idx];
            const char* shaderName  = (*shadersNames)[idx].name;

            char str[64];
            snprintf(str, sizeof(str), "(id: %d) %s", shaderId, shaderName);

            if (ImGui::Selectable(str, matData_.shaderId == shaderId))
            {
                // set another shader for material
                if (g_pFacade->SetMaterialShaderId(matData_.matId, shaderId))
                    matData_.shaderId = shaderId;
            }
        }

        ImGui::TreePop();
    }
    ImGui::Separator();
}

//---------------------------------------------------------
// Desc:   draw a list of textures which are bounded to the chosen material
//         (so we will be able to change them)
//---------------------------------------------------------
void UIMaterialsBrowser::DrawRelatedTextures()
{
    // push specific colors for borders around textures icons
    ImGui::PushStyleColor(ImGuiCol_Header, { 1,1,1,1 });
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, { 1,1,1,1 });
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, { 1,1,1,1 });

    ImGui::SetNextItemOpen(true, ImGuiCond_Appearing);

    if (ImGui::TreeNode("Textures"))
    {
        if (ImGui::Button("Add texture"))
        {
            showWndTextureAdd_ = true;
            modifyTexType_ = 0;
        }

        if (showWndTextureAdd_)
            ShowWndAddTexture();

        RenderTexturesTable();
        
        if (showTextureContextMenu_)
            ShowTextureContextMenu();

        if (showWndTextureLoad_)
            LoadTextureFromFile();

        if (showWndTextureUnbind_)
            UnbindTexture();

        ImGui::TreePop();
    }

    ImGui::PopStyleColor(3);
}

//---------------------------------------------------------
// Desc:  render a context menu after pressing RMB over some icon
//---------------------------------------------------------
void UIMaterialsBrowser::ShowMaterialContextMenu()
{
    if (ImGui::BeginPopupContextWindow())
    {
        showMaterialEditorWnd_ = ImGui::MenuItem("Edit", "");
        //showMaterialDeleteWnd_ = ImGui::MenuItem("Delete", "");

        // if any option in the context menu was chosed we hide the context menu
        if (showMaterialEditorWnd_ || showMaterialDeleteWnd_)
            showIconContextMenu_ = false;

        ImGui::EndPopup();
    }
}

//---------------------------------------------------------
//---------------------------------------------------------
void UIMaterialsBrowser::ShowWndAddTexture()
{
    ImGui::PushStyleColor(ImGuiCol_Header, { 1,1,1,1 });
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, { 1,1,1,1 });
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, { 1,1,1,1 });

    if (ImGui::Begin("Add texture", &showWndTextureAdd_, ImGuiWindowFlags_NoScrollbar))
    {
        ImGui::Text("Add a texture of another texture type");

        char buf[32]{ '\0' };
        const char** texTypesNames    = g_pFacade->GetTexTypesNames();
        const uint   numTexTypesNames = g_pFacade->GetNumTexTypesNames();
        const uint   selectedTexType  = modifyTexType_;

        if (ImGui::TreeNode("Select texture type"))
        {
            for (uint i = 0; i < numTexTypesNames; ++i)
            {
                const char* typeName = texTypesNames[i];
                const bool isSelected = (i == selectedTexType);

                char label[64]{ '\0' };
                sprintf(label, "[slot_%u]: %s", i, typeName);

                if (ImGui::Selectable(label, isSelected, ImGuiSelectableFlags_DontClosePopups))
                    modifyTexType_ = i;
            }

            ImGui::TreePop();
        }

        if (ImGui::Button("Load"))
            LoadTextureFromFile();

        // refresh info about selected material, so editor's fields are up to date
        GetMaterialDataByIdx(matData_.matId);
    }
    ImGui::End();
    ImGui::PopStyleColor(3);
}

//---------------------------------------------------------
// Desc:  render a context menu after pressing RMB over some icon
//---------------------------------------------------------
void UIMaterialsBrowser::ShowTextureContextMenu()
{
    const ImVec2 contextMenuPos(contextMenuPosX_, contextMenuPosY_);
    ImGui::SetNextWindowPos(contextMenuPos);

    if (ImGui::BeginPopupContextWindow())
    {
        showWndTextureSelect_ = ImGui::MenuItem("Select",   "select another loaded");
        showWndTextureLoad_   = ImGui::MenuItem("Load",     "load from file");
        showWndTextureUnbind_ = ImGui::MenuItem("Unbind",   "unbind from material");

        // if any option in the context menu was chosed we hide the context menu
        if (showWndTextureSelect_ || showWndTextureLoad_ || showWndTextureUnbind_)
            showTextureContextMenu_ = false;

        ImGui::EndPopup();
    }
}

//---------------------------------------------------------
// Desc:  render a table of 2 columns where:
//        on the left side we have info about a texture and
//        on the right side we have responsible texture icon
//---------------------------------------------------------
void UIMaterialsBrowser::RenderTexturesTable()
{
    const char** texTypesNames  = g_pFacade->GetTexTypesNames();
    const ImVec2 wndPos         = ImGui::GetItemRectMin();
    const ImVec2 iconSize       = { 96.0f, 96.0f };
    const ImVec2 padding        = { 20.0f, 20.0f };

    if (!texTypesNames)
        return;

    // setup upper-left position of the table
    ImGui::SetNextWindowPos(wndPos + padding);

    constexpr ImGuiTableFlags flags =
        ImGuiTableFlags_Borders |
        ImGuiTableFlags_BordersH |
        ImGuiTableFlags_BordersV |
        ImGuiTableFlags_BordersOuterH |
        ImGuiTableFlags_BordersOuterV |
        ImGuiTableFlags_BordersInnerH |
        ImGuiTableFlags_BordersInnerV |
        ImGuiTableFlags_BordersOuter |
        ImGuiTableFlags_BordersInner;


    if (ImGui::BeginTable("table", 2, flags))
    {
        const ImVec2 borderSize = { 2.0f, 2.0f };
        const float minRowHeight = iconSize.y + borderSize.y*4;

        for (index i = 0; i < NUM_TEX_TYPES; ++i)
        {
            const TexID id = matData_.textureIDs[i];
            
            // skip since we don't have any texture by this slot
            if (id == INVALID_TEX_ID)
                continue;


            ImGui::TableNextRow(ImGuiTableRowFlags_None, minRowHeight);

            //
            // first column (texture info)
            //
            ImGui::TableNextColumn();
            ImGui::Text("ID: %" PRIu32, id);
            ImGui::Text("Type: %s (%d)", texTypesNames[i], (int)i);

            //
            // second column (texture icon)
            //
            ImGui::TableNextColumn();
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, { 1,1,1,1 });
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, borderSize);

            const SRV* pSRV = g_pFacade->GetTexViewById(id);
            char imgButtonId[32]{ '\0' };
            sprintf(imgButtonId, "##tex_icon %d", (int)i);
            ImGui::ImageButton(imgButtonId, (ImTextureID)pSRV, iconSize);

            // select a texture when click RMB on some icon and open a context menu
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_RectOnly) &&
                ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            {
                // where to show a context menu
                const ImVec2 mousePos = ImGui::GetIO().MousePos;
                contextMenuPosX_ = mousePos.x;
                contextMenuPosY_ = mousePos.y;

                showTextureContextMenu_ = true;
                modifyTexId_            = id;
                modifyTexType_          = (uint)i;
            }

            ImGui::PopStyleColor();
            ImGui::PopStyleVar();          
        }

        ImGui::EndTable();
    }
}

//---------------------------------------------------------
// Desc:  selected another texture for material among
//        the textures which are already loaded into project
//---------------------------------------------------------
void UIMaterialsBrowser::SelectTexture()
{
    assert(0 && "IMPLEMENT ME");
}

//---------------------------------------------------------
// Desc:  load another texture from file and bind it
//        to the selected material at particular texture slot
//---------------------------------------------------------
void UIMaterialsBrowser::LoadTextureFromFile()
{
    // open dialog window to choose another texture, so we will get its path
    std::string texPath;
    DialogWndFileOpen(texPath);

    // if we didn't choose any file and close the dialog window
    if (texPath.empty())
        return;

    const TexID texId = g_pFacade->LoadTextureFromFile(texPath.c_str());

    if (texId == 0)
    {
        LogErr(LOG, "can't load a texture from file: %s", texPath.c_str());
        showWndTextureLoad_ = false;
        return;
    }

    // set another texture (by id) for material (by id)
    g_pFacade->SetMaterialTexture(matData_.matId, texId, modifyTexType_);

    // update icons in material/texture browsers since we changed a texture
    g_EditorState.bNeedUpdateMatBrowserIcons = true;
    g_EditorState.bNeedUpdateTexBrowserIcons = true;

    showWndTextureLoad_    = false;
}

//---------------------------------------------------------
// Desc:  show modal window to unbind a texture from material
//        (but don't delete this texture resource by itself)
//---------------------------------------------------------
void UIMaterialsBrowser::UnbindTexture()
{
    ImGui::OpenPopup("Unbind?");

    // Always center this window when appearing
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));


    if (ImGui::BeginPopupModal("Unbind?", NULL, ImGuiWindowFlags_AlwaysAutoResize))
    {
        if (modifyTexType_ >= NUM_TEX_TYPES)
        {
            LogErr(LOG, "you want to unbind a texture by wrong tex type: %d", (int)modifyTexType_);
            ImGui::EndPopup();
            return;
        }

        const char* texTypesName = g_pFacade->GetTexTypeName(modifyTexType_);

        ImGui::Text("Do you really want to unbind this texture?");
        ImGui::Text("ID:   %" PRIu32, modifyTexId_);
        ImGui::Text("Type: %s (%u)", texTypesName, modifyTexType_);
        ImGui::Separator();

        //-----------------------------------------

        // unbind texture
        if (ImGui::Button("OK", ImVec2(120, 0)))
        {
            g_pFacade->SetMaterialTexture(matData_.matId, 0, modifyTexType_);
            showWndTextureUnbind_  = false;

            // refresh info about selected material, so editor's fields are up to date
            GetMaterialDataByIdx(matData_.matId);

            ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();

        // cancel unbinding
        if (ImGui::Button("Cancel", ImVec2(120, 0)))
        {
            showWndTextureUnbind_ = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

//---------------------------------------------------------
// did we resize the materials' browser window since the prev frame?
//---------------------------------------------------------
bool UIMaterialsBrowser::IsWndResized()
{
    static ImVec2 prevSize = ImGui::GetWindowSize();
    ImVec2 currSize = ImGui::GetWindowSize();

    if (prevSize != currSize)
    {
        prevSize = currSize;
        return true;
    }

    return false;
}

} // namespace UI
