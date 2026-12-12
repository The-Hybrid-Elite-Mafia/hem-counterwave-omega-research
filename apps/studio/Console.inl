// StudioApp view. Controls route through the same transport, session and export paths as compact mode.
hem::Hardware panel_;
Spectrum spec_;
GLuint heat_{};
bool compact_=false;
void drawSpectrum(){
    auto& p=panel_;
    auto source=engine_.requestedSource();
    int i=int(source);
    const Track* a=session_.track(i>=kTransportCount?engineSlot(source):i<3?Slot(i):Slot::Original);
    const Track* b=i>=3&&i<7?session_.track(i%2?Slot::Gentle:Slot::Deep):nullptr;
    if(!a||(i>=3&&i<7&&!b))return;
    int old=spec_.completed;
    spec_.advance(a,b,viewStart_,viewLen_);
    if(old!=spec_.completed||spec_.completed<Spectrum::cols||!heat_){
        if(!heat_)glGenTextures(1,&heat_);
        glBindTexture(GL_TEXTURE_2D,heat_);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,Spectrum::cols,Spectrum::rows,0,GL_RGBA,GL_UNSIGNED_BYTE,spec_.pixels.data());
        glBindTexture(GL_TEXTURE_2D,0);
    }
    auto tl=p.at(263,289),br=p.at(795,430);
    p.dl->AddImage(heat_,tl,br);
    float progress=float((engine_.positionSeconds()-viewStart_)/viewLen_);
    if(progress>=0&&progress<=1){
        float x=tl.x+progress*(br.x-tl.x);
        p.dl->AddLine({x,tl.y},{x,br.y},hem::kCyan,1.5f);
    }
    ImGui::SetCursorScreenPos(tl);
    ImGui::InvisibleButton("##spec",{br.x-tl.x,br.y-tl.y});
    if(ImGui::IsItemHovered()){
        auto m=ImGui::GetMousePos();
        double sec=viewStart_+viewLen_*(m.x-tl.x)/(br.x-tl.x);
        ImGui::SetTooltip("%s   ~%.0f Hz",fmtTime(sec).c_str(),a->sampleRate*.5*(br.y-m.y)/(br.y-tl.y));
        if(ImGui::IsItemClicked())engine_.seekSeconds(sec);
    }
}
void console(float w,float h){
    auto& p=panel_;
    p.begin(w,h);
    auto& song=session_.song();
    bool loaded=song.loaded;
    auto src=engine_.requestedSource();
    auto cur=int(src);
    auto plan=session_.survey();
    bool idle=session_.progress()<0;
    auto light=Preset::GentleClean, deep=Preset::DeepClean;
    auto pos=[&](float x,float y){ImGui::SetCursorScreenPos(p.at(x,y));};
    auto box=[&](float x,float y,float width,float height,const std::string& title,ImU32 color=hem::kText){
        p.glass(x,y,width,height);p.label(x,y,width,height,title,color);
    };
    ImGui::PushFont(small_);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{6,5});
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{5,3});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{5,4});
    ImGui::PushStyleColor(ImGuiCol_ChildBg,hem::rgb(8,15,18,209));
    if(p.key("IMPORT",64,74,111,29,idle))openDialog();
    if(p.key("ANALYZE SONG",185,74,115,29,loaded&&idle&&!plan))session_.analyze();
    if(p.key("ORIGINAL",309,74,123,29,loaded,loaded&&cur==0))selectSource(Source::Before);
    if(p.key("EXPORT LIGHT",441,74,103,29,session_.render(light).state==RenderState::Ready))saveFiles(light);
    if(p.key("EXPORT DEEP",552,74,105,29,session_.render(deep).state==RenderState::Ready))saveFiles(deep);
    if(p.key("COMPACT",665,74,102,29,true))compact_=true;
    box(798,74,286,30,loaded?song.name:"DROP WAV  /  FLAC  /  MP3",hem::kCyan);
    box(6,112,243,20,"RESTORATION   /   REVIEW & APPROVE");
    pos(7,134);drawCleanPanel(242*p.sx,403*p.sy);
    box(8,550,237,40,loaded?fmtTime(song.durationSeconds)+"    /    "+song.formatLabel:"ALL REPAIRS OFF",hem::kCyan);
    box(261,113,536,20,loaded?std::string("WAVEFORM    /    ")+sourceLabel(src)+"    /    SHIFT + DRAG TO LOOP":"FULL-SONG ANALYSIS & RESTORATION");
    pos(262,137);drawWaveformPanel(534*p.sx,131*p.sy);
    box(262,269,535,18,"SPECTROGRAM    /    1024 HANN    /    0 Hz TO NYQUIST    /    SAMPLED VIEW");
    p.glass(262,288,534,143);
    if(loaded)drawSpectrum();
    box(262,432,534,28,session_.scanning()?"Analyzing entire song...":plan&&status_.starts_with("Original loaded")?"Review findings and select only repairs you want to try.":status_.empty()?"Import a song to begin. Analysis and repairs require your approval.":status_,statusError_?hem::kAmber:hem::kText);
    if(ImGui::IsMouseHoveringRect(p.at(262,432),p.at(796,460))&&!status_.empty())ImGui::SetTooltip("%s",status_.c_str());
    const char* names[]={"INPUT","LIGHT","DEEP","DIFF L","DIFF D","ADD L","ADD D"};
    for(int i=0;i<7;i++)if(p.key(names[i],261+float(i)*77,466,74,23,engine_.sourceAvailable(Source(i)),loaded&&i==cur))selectSource(Source(i));
    p.glass(275,495,208,35);
    if(p.key("Back 5 seconds",277,497,48,31,loaded,false,386))engine_.seekSeconds(std::max(0.,engine_.positionSeconds()-5));
    if(p.key("Stop",329,497,48,31,loaded,false,523))engine_.stop();
    if(engine_.isPlaying()){
        if(p.key("PAUSE",381,497,48,31,loaded,true))togglePlay();
    }else if(p.key("Play",381,497,48,31,loaded,false,659))togglePlay();
    if(p.key("Forward 5 seconds",433,497,48,31,loaded,false,795))engine_.seekSeconds(std::min(song.durationSeconds,engine_.positionSeconds()+5));
    box(500,499,160,28,fmtTime(engine_.positionSeconds())+"   /   "+fmtTime(song.durationSeconds),hem::kCyan);
    if(p.key("Loop",686,498,47,32,loaded&&loopB_>loopA_,loopOn_,931))setLoop(!loopOn_,loopA_,loopB_);
    if(p.key("FIT",739,499,55,29,loaded)){viewStart_=0;viewLen_=song.durationSeconds;}
    box(813,112,267,30,"MONITOR LEVEL     /     PLAYBACK ONLY");
    p.glass(814,149,83,76);p.glass(996,149,82,76);
    p.label(814,149,83,76,fmtDb(monitorDb_),hem::kCyan);
    if(p.key("RESET",999,172,75,29,true)){monitorDb_=0;engine_.setMonitorGainDb(0);}
    if(p.dial("Monitor",946,190,32,monitorDb_,-40,0))engine_.setMonitorGainDb(monitorDb_);
    p.glass(810,238,272,184);
    pos(812,239);drawReport(268*p.sx,182*p.sy);
    box(812,429,269,20,"RESIDUAL BOOST   /   PLAYBACK ONLY");
    p.glass(814,451,265,69);
    if(p.dial("Residual boost",873,486,28,boostDb_,0,30))engine_.setRemovedBoostDb(boostDb_);
    p.label(921,455,140,30,fmtDb(boostDb_),hem::kAmber);
    if(p.key("RESET BOOST",938,486,100,25,true)){boostDb_=0;engine_.setRemovedBoostDb(0);}
    box(264,539,201,59,loaded?std::to_string(int(song.sampleRate))+" Hz    /    "+std::to_string(song.channels)+" CH":"NO INPUT");
    p.glass(472,539,364,59);
    auto m=engine_.meters();
    for(int ch=0;ch<2;ch++){
        float y=545+float(ch)*24;
        float peak=engine_.isPlaying()?m.peak[ch]:0;
        float fraction=float(std::clamp(1.+linToDb(peak)/48.,0.,1.));
        p.label(473,y,22,21,ch?"R":"L");
        p.dl->AddImage(p.parts,p.at(496,y),p.at(748,y+21),p.uv(406,541),p.uv(749,584),hem::rgb(38,38,38));
        if(fraction>0)p.dl->AddImage(p.parts,p.at(496,y),p.at(496+252*fraction,y+21),p.uv(406,541),p.uv(406+343*fraction,584));
        p.label(749,y,83,21,peak>0?fmtDb(linToDb(peak))+"FS":"-- dBFS",peak>1?hem::kOver:hem::kCyan);
    }
    p.glass(850,539,229,59);
    p.label(850,544,229,21,"OMEGA   v" CW_VERSION "    /    MASTERING OFF");
    p.label(850,568,229,21,loaded?audioInfo_:"OFFLINE    /    RESEARCH EDITION",hem::kTextDim,9);
    if(loaded&&ImGui::IsMouseHoveringRect(p.at(850,539),p.at(1079,598)))ImGui::SetTooltip("%s",audioInfo_.c_str());
    ImGui::PopStyleColor();ImGui::PopStyleVar(3);ImGui::PopFont();
}
