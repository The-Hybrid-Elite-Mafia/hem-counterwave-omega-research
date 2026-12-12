#pragma once
#include "apps/studio/HemTheme.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>

namespace cw::studio::hem {
// All design coordinates are in the 1088 x 612 faceplate reference space.
// Upload once on the context thread. No image processing on the audio thread.
struct Hardware {
    GLuint plate{}, parts{};
    float ox{},oy{},sx{},sy{};
    ImDrawList* dl{};
    ImVec2 at(float x,float y)const{return {ox+x*sx,oy+y*sy};}
    static ImVec2 uv(float x,float y){return {x/1088.f,y/612.f};}
    void release(){
        glDeleteTextures(1,&parts);glDeleteTextures(1,&plate);
        plate=parts=0;
    }
    void load(const std::filesystem::path& file){
        std::ifstream in(file,std::ios::binary);
        char magic[8];
        if(!in.read(magic,8)||std::string(magic,8)!="HEMGL005")return;
        std::vector<unsigned char> pixels(2720*1530*4);
        for(auto id:{&plate,&parts}){
            if(!in.read(reinterpret_cast<char*>(pixels.data()),std::streamsize(pixels.size()))){release();return;}
            glGenTextures(1,id);
            glBindTexture(GL_TEXTURE_2D,*id);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,2720,1530,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
            glBindTexture(GL_TEXTURE_2D,0);
            if(glGetError()!=GL_NO_ERROR){release();return;}
        }
    }
    void begin(float w,float h){
        dl=ImGui::GetWindowDrawList();
        float scale=std::min(w/1088.f,h/612.f);
        sx=sy=scale;ox=(w-1088*sx)/2;oy=(h-612*sy)/2;
        dl->AddImage(plate,at(0,0),at(1088,612));
    }
    void glass(float x,float y,float w,float h){
        dl->AddImage(plate,at(x,y),at(x+w,y+h),uv(270,292),uv(790,390));
        dl->AddRect(at(x,y),at(x+w,y+h),rgb(60,69,76),2);
    }
    void label(float x,float y,float w,float h,const std::string& text,ImU32 color=kText,float size=10){
        auto f=ImGui::GetFont();
        float fs=std::round(size*sy);
        auto box=f->CalcTextSizeA(fs,1e8f,0,text.c_str());
        auto a=at(x,y),b=at(x+w,y+h);
        dl->PushClipRect(a,b,true);
        dl->AddText(f,fs,{a.x+std::max(3.f,(w*sx-box.x)/2),a.y+(h*sy-box.y)/2},color,text.c_str());
        dl->PopClipRect();
    }
    bool key(const char* name,float x,float y,float w,float h,bool enabled,bool on=false,float sprite=0){
        auto a=at(x,y),b=at(x+w,y+h);
        ImGui::SetCursorScreenPos(a);
        ImGui::BeginDisabled(!enabled);
        bool hit=ImGui::InvisibleButton(name,{w*sx,h*sy},ImGuiButtonFlags_EnableNav);
        bool down=ImGui::IsItemActive(),hover=ImGui::IsItemHovered()||ImGui::IsItemFocused();
        ImGui::EndDisabled();
        if(sprite!=0){
            if(down)a.y+=2;
            dl->AddImage(parts,a,b,uv(sprite,428),uv(sprite+121,515),enabled?IM_COL32_WHITE:rgb(94,98,102));
            if(hover)ImGui::SetTooltip("%s",name);
        }else{
            dl->AddImage(plate,a,b,uv(67,76),uv(172,101),down?rgb(130,130,130):IM_COL32_WHITE);
            label(x,y+(down?1.f:0.f),w,h,name,!enabled?kTextDim:on?kCyan:kText,9.7f);
        }
        if(on||hover)dl->AddRect(a,b,on?kCyan:kAmber,4,0,1.4f);
        return hit&&enabled;
    }

    // Orthographic view of a turned cylinder. Project each ring at its own depth,
    // shade the bevel by its surface normal, then texture the cap from the atlas.
    bool dial(const char* id,float x,float y,float r,float& db,float lo,float hi){
        auto c=at(x,y);
        float R=r*sy;
        ImGui::SetCursorScreenPos(at(x-r,y-r));
        ImGui::InvisibleButton(id,{2*R,2*R},ImGuiButtonFlags_EnableNav);
        bool active=ImGui::IsItemActive(),hover=ImGui::IsItemHovered();
        float before=db;
        if(active)db-=ImGui::GetIO().MouseDelta.y*(hi-lo)/(170*sy);
        if(ImGui::IsItemFocused()&&ImGui::GetIO().KeyShift){
            if(ImGui::IsKeyPressed(ImGuiKey_RightArrow))db+=.5f;
            if(ImGui::IsKeyPressed(ImGuiKey_LeftArrow))db-=.5f;
        }
        if(hover&&ImGui::IsMouseDoubleClicked(0))db=0;
        db=std::clamp(db,lo,hi);
        if(active||hover)ImGui::SetTooltip("%s  %+.1f dB\nDrag vertically / double click to reset",id,double(db));
        float turn=db/(hi-lo)*2.45f;
        dl->AddCircleFilled({c.x+2,c.y+R*.14f},R*1.05f,rgb(0,0,0,190),64);
        auto project=[&](float t,float radius,float z){
            return ImVec2(c.x+R*radius*std::sin(t),c.y-R*(.9848f*radius*std::cos(t)+.17365f*z));
        };
        for(int i=0;i<96;i++){
            float a=float(i)*6.2831853f/96,b=float(i+1)*6.2831853f/96;
            float light=.5f+.5f*std::cos(a+.78f);
            unsigned v=unsigned(38+155*light+54*std::pow(light,18.f));
            if(std::cos((a+b)*.5f)<0)
                dl->AddQuadFilled(project(a,1,-.39f),project(b,1,-.39f),project(b,1,.15f),project(a,1,.15f),
                                  i%2?rgb(v/2,v/2,v/2+6):rgb(v/4,v/4,v/4+6));
            dl->AddQuadFilled(project(a,1,.15f),project(b,1,.15f),project(b,.92f,.28f),project(a,.92f,.28f),rgb(v,v,v+7));
        }
        // Unmarked interior of brushed metal cap, fixed overhead light.
        auto center=project(0,0,.28f);
        dl->AddCircleFilled(center,R*.93f,rgb(14,17,19),80);
        dl->PushTextureID(parts);
        auto tex=[](float t){return uv(984+44*std::sin(t),155+44*std::abs(std::cos(t)));};
        for(int i=0;i<96;++i){
            float a=float(i)*6.2831853f/96,b=float(i+1)*6.2831853f/96;
            dl->PrimReserve(6,4);
            dl->PrimQuadUV(center,project(a,.86f,.28f),project(b,.86f,.28f),center,
                           uv(984,155),tex(a),tex(b),uv(984,155),IM_COL32_WHITE);
        }
        dl->PopTextureID();
        auto p=project(turn,.41f,.28f),q=project(turn,.84f,.28f);
        dl->AddLine(p,q,rgb(6,14,18),R*.16f);
        dl->AddLine(p,q,active||db!=0?kCyan:kText,R*.08f);
        for(int tick=-10;tick<=10;tick++){
            float angle=float(tick)*.245f;
            dl->AddLine(project(angle,1.055f,.2f),project(angle,tick%5?1.105f:1.15f,.2f),tick==0?kText:rgb(116,131,137),1.2f);
        }
        if(db!=0){
            dl->PathArcTo(center,R*.903f,-1.5707963f+std::min(0.f,turn),-1.5707963f+std::max(0.f,turn),36);
            dl->PathStroke(kCyan,0,2.f);
        }
        if(active||hover)dl->AddCircle(center,R*1.02f,kCyan,64,1.5f);
        return before!=db;
    }
};
}
