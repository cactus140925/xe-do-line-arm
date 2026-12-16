#pragma once
// UART0 replies only to a request. No startup print or free-running telemetry.
void emit(char* body){
  size_t n=strlen(body);
  if(Console.availableForWrite()>=(int)n+8){Console.write((const uint8_t*)"[LR6] ",6);Console.write((const uint8_t*)body,n);Console.write((const uint8_t*)"\n",1);}
}
void response(uint16_t id,const char* op,const char* error,bool config){
  static char b[1024];/* v6.23: 800 -> 1024 (HELLO ~780 byte + so thuc dai) */int n=snprintf(b,sizeof(b),"{\"v\":6,\"role\":\"sensor\",\"id\":%u,\"op\":\"%s\",\"ok\":%u,\"error\":\"%s\",\"units\":\"PWM\"",id,op,error?0:1,error?error:"");
  if(config)n+=snprintf(b+n,sizeof(b)-n,",\"schema\":6,\"kp\":%.6g,\"ki\":%.6g,\"kd\":%.6g,\"base\":%.6g,\"maximum\":%.6g,\"leftAtT\":%lu,\"saved\":%u,\"turnControl\":1,\"probe\":%.6g,\"turn\":%.6g,\"timedJunction\":0,\"reactiveJunction\":1,\"junctionPolicy\":%lu,\"arcMs\":%lu,\"finishMs\":%lu,\"pilink\":1,\"arm\":1,\"tof\":1,\"pickmode\":%u,\"seeMm\":%u,\"revExtra\":%lu,\"pickMode\":%u,\"camMm\":%d,\"camR\":%d,\"pickSaved\":%u,\"homeOn\":%u,\"homePwm\":%d,\"homeKp\":%.4g,\"homeKd\":%.4g,\"homeOut\":%d,\"homeSaved\":%u,\"picheck\":%u,\"plan\":\"%s\",\"fence\":1,\"fEdge\":%u,\"fBack\":%u,\"fPwm\":%d,\"fArc\":%u,\"fMute\":%u,\"fSaved\":%u,\"fExtra\":%u,\"fInner\":%d,\"fShift\":%d,\"mpOn\":%u,\"mpWmin\":%u,\"mpGap\":%u,\"mpWmax\":%u,\"mpSlow\":%u,\"mpSaved\":%u,\"autoRun\":%u,\"autoSaved\":%u,\"round\":%u,\"r2Unsure\":%u,\"pidOld\":%u,\"r1Base\":%.6g,\"r1Kp\":%.6g,\"r1Kd\":%.6g,\"r1Saved\":%u,\"cruiseNow\":%d,\"alertR1\":%lu,\"r1Old\":%u,\"pwmTop\":%d",pid.kp,pid.ki,pid.kd,pid.base,pid.maximum,(unsigned long)pid.leftAtT,pidSaved,pid.probe,pid.turn,(unsigned long)pid.junctionPolicy,(unsigned long)pid.arcMs,(unsigned long)pid.finishMs,(unsigned)(PiCfg::SIDE_AUTO?1:0),(unsigned)Pi::seeMm,(unsigned long)Pi::revExtraMs,(unsigned)Pi::pickMode,(int)Pi::camMm,(int)Pi::camMmR,(unsigned)(pickSaved?1:0),(unsigned)(HomeCfg::ENABLED?1:0),Home::pwm,Home::kp,Home::kd,Home::exitMoreMs,(unsigned)(homeSaved?1:0),(unsigned)(PiCfg::PI_CHECK?1:0),ROUTE_PLAN,(unsigned)(Fence::edgeOn?1:0),(unsigned)Fence::backMs,Fence::backPwm,(unsigned)Fence::arcMs,(unsigned)(Fence::muteOn?1:0),(unsigned)(fenceSaved?1:0),(unsigned)Fence::extraMs,Fence::innerPwm,Fence::shiftMm,(unsigned)(Pi::multiOn?1:0),(unsigned)Pi::wMinMm,(unsigned)Pi::gapMm,(unsigned)Pi::wMaxMm,(unsigned)Pi::slowPct,(unsigned)(multiSaved?1:0),(unsigned)(Pi::autoOn?1:0),(unsigned)(autoSaved?1:0),(unsigned)PiCfg::ROUND,(unsigned)(PiCfg::R2_UNSURE_GO?1:0),(unsigned)(pidOld?1:0),sp1.base,sp1.kp,sp1.kd,(unsigned)(sp1Saved?1:0),nav.cfg.cruise,(unsigned long)PiCfg::ALERT_MS_R1,(unsigned)(sp1Old?1:0),(int)Settings::PWM_TOP);
  if(config)n+=snprintf(b+n,sizeof(b)-n,",\"skipRun\":%u,\"skipSaved\":%u,\"skipSteps\":\"%s\"",(unsigned)SegSkip::on,(unsigned)SegSkip::saved,SegSkip::list);   // v6.30   // v6.24: toc do vong 1   // v6.23: round 0 = chon tren web, 1/2 = ban co dinh
  snprintf(b+n,sizeof(b)-n,"}");emit(b);
}
void snapshot(uint16_t id){
  char hx[48];Pi::lastHex(hx);
  static char b[2048];/* v6.17: 1600 -> 2048 (chk / piCam / memo) */uint32_t ms=line.calibration==Robot::CAL_RUNNING?millis()-line.calStarted:line.calibration==Robot::CAL_NONE?0:8000;
  if(ms>8000)ms=8000;
  int n=snprintf(b,sizeof(b),"{\"v\":6,\"role\":\"sensor\",\"id\":%u,\"op\":\"SNAP\",\"ok\":1,\"ms\":%lu,\"sample\":%lu,\"age\":%lu,\"cal\":%u,\"calMs\":%lu,\"validMask\":%u,\"run\":%u,\"found\":%u,\"pos\":%d,\"mask\":%u,\"nav\":%u,\"junctions\":%lu,\"diamonds\":%lu,\"jx\":%u,\"jxSat\":%u,\"jxPre\":%u,\"jxL\":%d,\"jxR\":%d,\"plan\":%u,\"planLen\":%u,\"route\":\"%s\",\"hist\":\"%s\",\"choice\":%d,\"track\":%d,\"L\":%d,\"R\":%d,\"motorFresh\":%u,\"motorFault\":%u,\"buttons\":%u,\"action\":%u,\"result\":%u,\"stop\":%u,\"pi\":%u,\"piAge\":%lu,\"piRx\":%lu,\"piBad\":%lu,\"trash\":%lu,\"trashIgn\":%lu,\"alert\":%u,\"pick\":%u,\"home\":%u,\"camIgn\":%lu,\"piJunk\":%lu,\"piOk\":%lu,\"piHex\":\"%s\",\"tofL\":%d,\"tofR\":%d,\"tofOk\":%u,\"tofDiag\":%u,\"tofRt\":[%u,%u],\"side\":%u,\"rev\":%lu,\"armOn\":%u,\"armF\":%u,\"armB\":%u,\"armSpd\":%u,\"armRx\":%lu,\"edge\":[%lu,%lu,%u],\"tofN\":[%lu,%lu],\"tofSig\":[%u,%u],\"tofAmb\":[%u,%u],\"tofV\":%u,\"clu\":[%lu,%lu,%lu,%d,%u],\"chk\":[%u,%u,%u,%lu,%u,\"%c\",%u],\"chkN\":[%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%u,%lu,%lu],\"piCam\":[%u,%u,%u],\"memo\":[%u,%u,%lu,%lu,%lu,%u,%u,%ld,%ld,%u],\"jun\":[%lu,%lu,%lu],\"fen\":[%u,%ld,%ld,%u,%d,%lu,%lu,%lu,%lu,%lu,%u,%lu,%lu,%d],\"mp\":[%u,%u,%u,%lu,%lu,%lu],\"piLink\":[%u,%u,%lu,%lu],\"raw\":[",
    id,(unsigned long)millis(),(unsigned long)line.sequence,(unsigned long)(line.hasSample?millis()-line.sampleAt:65535),line.calibration,(unsigned long)ms,line.validMask,running,line.found,line.position,line.mask,(unsigned)nav.state,(unsigned long)nav.junctions,(unsigned long)nav.diamonds,(unsigned)nav.lastClass,(unsigned)nav.lastSat,(unsigned)nav.lastPre,(int)nav.lastOrderL,(int)nav.lastOrderR,(unsigned)nav.planIndex,(unsigned)(sizeof(ROUTE_PLAN)-1),ROUTE_PLAN,nav.hist,(int)nav.choice,nav.trackingValid?nav.trackingPosition:32767,Pi::outL(),Pi::outR(),motorFresh(),motor.state,motor.age,motor.calibration,motor.result,stopReason,
    Pi::alive(millis()),(unsigned long)Pi::age(millis()),(unsigned long)Pi::rxBytes,(unsigned long)Pi::badLines,(unsigned long)Pi::events,(unsigned long)Pi::ignored,(unsigned)Pi::phase,(unsigned)(Pi::waitingPick()?1:0),(unsigned)Home::phase,(unsigned long)Pi::camIgnored,(unsigned long)Pi::junkBytes,(unsigned long)Pi::goodLines,hx,
    Pi::tofOk[0]?(int)Pi::tofMm[0]:-1,Pi::tofOk[1]?(int)Pi::tofMm[1]:-1,(unsigned)(Pi::tofAlive(millis())?1:0),(unsigned)Pi::tofDiag,(unsigned)Pi::tofRetry[0],(unsigned)Pi::tofRetry[1],(unsigned)Pi::sideStops,(unsigned long)Pi::reverses,
    (unsigned)Arm::stOnline,(unsigned)Arm::stFlags,(unsigned)Arm::stButtons,(unsigned)Arm::stSpeed,(unsigned long)Arm::frames(),(unsigned long)EdgeGuard::zones,(unsigned long)EdgeGuard::rejects,(unsigned)EdgeGuard::phase,
    (unsigned long)Pi::tofNoise[0],(unsigned long)Pi::tofNoise[1],(unsigned)Pi::tofSig[0],(unsigned)Pi::tofSig[1],(unsigned)Pi::tofAmb[0],(unsigned)Pi::tofAmb[1],(unsigned)(Pi::motorV614?1:0),
    (unsigned long)(Pi::lastClusterNav/Pi::navPerMm()),(unsigned long)Pi::revNeedMs,(unsigned long)Pi::centered,(int)Pi::passSide,(unsigned)Pi::lastDistMm,
    (unsigned)Pi::ckState,(unsigned)Pi::ckResult,(unsigned)Pi::ckCount,(unsigned long)Pi::ckMs,(unsigned)(Pi::ckSends>255?255:Pi::ckSends),Pi::ckSide,(unsigned)Pi::ckDist,   // v6.17
    (unsigned long)Pi::nRed,(unsigned long)Pi::nNot,(unsigned long)Pi::nUnk,(unsigned long)Pi::nCal,(unsigned long)Pi::nNoAns,(unsigned long)Pi::nStale,(unsigned long)Pi::nBusy,(unsigned long)Pi::nMissed,(unsigned long)Pi::nKnown,(unsigned)(Pi::autoOn?1:0),(unsigned long)Pi::autoGoes,(unsigned long)Pi::btnGoes,   // v6.21f; v6.23: btnGoes
    (unsigned)Pi::piCam[0],(unsigned)Pi::piCam[1],(unsigned)(Pi::piStatusAlive(millis())?1:0),
    (unsigned)(Memo::ok?1:0),(unsigned)Memo::n,(unsigned long)Memo::nodes,(unsigned long)Memo::lost,(unsigned long)Memo::skipped,(unsigned)Memo::count(Memo::RED),(unsigned)Memo::count(Memo::NOT_RED),(long)Memo::nx,(long)Memo::ny,(unsigned)Memo::h,
    (unsigned long)Pi::jStops,(unsigned long)Pi::scans,(unsigned long)Pi::scanAborts,   // v6.17a
    (unsigned)(Fence::known()?1:0),(long)Fence::nx,(long)Fence::ny,(unsigned)Fence::h,(int)Fence::outerSide(),(unsigned long)nav.edgeTurns,(unsigned long)nav.edgeTouches,(unsigned long)Fence::mutedSamples[0],(unsigned long)Fence::mutedSamples[1],(unsigned long)Fence::lost,(unsigned)nav.edgeStage,(unsigned long)nav.wideTurns,(unsigned long)nav.wideFallbacks,nav.biasUsed,   // v6.19
    (unsigned)(Pi::mpIdx+1),(unsigned)Pi::mpN,(unsigned)Pi::mpRed,(unsigned long)Pi::multiStops,(unsigned long)Pi::multiPoints,(unsigned long)Pi::slowPasses,
    (unsigned)(LR_PI_USB_OK?1:0),(unsigned)PiIO::src(millis()),(unsigned long)PiIO::rxCnt[0],(unsigned long)PiIO::rxCnt[1]);   // v6.26: [co USB, cong dang song bit0 GPIO bit1 USB, byte GPIO, byte USB]   // v6.20; v6.22: so lan chay cham qua vat
  for(uint8_t group=0;group<3;group++){
    if(group)n+=snprintf(b+n,sizeof(b)-n,group==1?"],\"den\":[":"],\"span\":[");
    for(uint8_t i=0;i<8;i++)n+=snprintf(b+n,sizeof(b)-n,"%s%u",i?",":"",group==0?line.raw[i]:group==1?line.den[i]:line.span[i]);
  }
  snprintf(b+n,sizeof(b)-n,"]}");emit(b);
}
bool parseNumber(const char* text,float& out){if(!text||!*text)return false;char* end=nullptr;out=strtof(text,&end);return end&&!*end&&isfinite(out);}
void usbCommand(char* text){
  char* save=nullptr;char* token=strtok_r(text," \t",&save);if(!token||token[0]!='@'||!token[1]||strlen(token+1)>5||strspn(token+1,"0123456789")!=strlen(token+1))return;
  unsigned long number=strtoul(token+1,nullptr,10);if(number<1||number>65535)return;uint16_t id=(uint16_t)number;
  char* op=strtok_r(nullptr," \t",&save);if(!op||strlen(op)>8||strspn(op,"ABCDEFGHIJKLMNOPQRSTUVWXYZ")!=strlen(op))return;
  float args[11]={};uint8_t count=0;
  while((token=strtok_r(nullptr," \t",&save))){if(count>=11||!parseNumber(token,args[count])){response(id,op,"Tham so sai",false);return;}++count;}
  if(strcmp(op,"HELLO")==0&&!count){response(id,op,nullptr,true);return;}
  if(strcmp(op,"GET")==0&&!count){response(id,op,nullptr,true);return;}
  if(strcmp(op,"SNAP")==0&&!count){snapshot(id);return;}
  if(strcmp(op,"RESUME")==0&&!count){response(id,op,Pi::resume(millis())?nullptr:"Xe khong dang cho nhat rac",false);return;}   // v6.12
  if(strcmp(op,"HOME")==0&&count==4){   // v6.13: @id HOME <pwm 40..80> <kp 0..5> <kd 0..10> <lui them ms 0..3000>
    if(!homeValid(args[0],args[1],args[2],args[3])){response(id,op,"PWM 40..80, Kp 0..5, Kd 0..10, lui them 0..3000 ms",false);return;}
    if(running){response(id,op,"Dung xe truoc khi luu",false);return;}
    response(id,op,saveHome((int)args[0],args[1],args[2],(int)args[3])?nullptr:"Ghi Flash loi",true);return;}
  if(strcmp(op,"PICK")==0&&(count==2||count==4||count==5)){   // @id PICK <mm 100..300> <lui them ms 0..1500> [<che do 0/1> <camera mm>] [v6.16: <camera PHAI mm>]
    if(args[0]!=floorf(args[0])||args[1]!=floorf(args[1])||!pickValid((uint32_t)args[0],(uint32_t)args[1])||args[0]<0||args[1]<0){response(id,op,"Khoang cach 100..300 mm, lui them 0..1500 ms",false);return;}
    uint8_t mode=Pi::pickMode;int16_t camL=Pi::camMm,camR=Pi::camMmR;
    if(count>=4){
      bool ok=args[2]==floorf(args[2])&&args[3]==floorf(args[3])&&pickValid2((uint32_t)(args[2]<0?9:args[2]),(int32_t)args[3]);
      if(count==5)ok=ok&&args[4]==floorf(args[4])&&pickValid2(0,(int32_t)args[4]);
      if(!ok){response(id,op,"Che do 0/1, camera -100..200 mm",false);return;}
      mode=(uint8_t)args[2];camL=(int16_t)args[3];camR=count==5?(int16_t)args[4]:camL;}
    if(running){response(id,op,"Dung xe truoc khi luu",false);return;}
    response(id,op,savePick((uint16_t)args[0],(uint16_t)args[1],mode,camL,camR)?nullptr:"Ghi Flash loi",true);return;}
  if(strcmp(op,"PICHECK")==0&&count==1&&(args[0]==0||args[0]==1)){   // v6.17: @id PICHECK <0 trai / 1 phai>: xe dung, hoi Pi camera ben do (RED -> coi)
    if(!PiCfg::PI_CHECK){response(id,op,"Ban nay khong bat hoi mau Pi",false);return;}
    response(id,op,Pi::testCheck((int)args[0],millis())?nullptr:"Dung xe va cho lan kiem truoc xong",false);return;}
  if(strcmp(op,"FENCE")==0&&(count==5||count==8)){   // v6.19: @id FENCE <quat mep san 0/1> <lui toi da ms 0..3000> <PWM lui 35..80> <vong cung ms 0..6000> <tat cam bien phia hang rao 0/1>
    // v6.19b: them <lui them ms 0..3000> <PWM banh trong 0..80> <bam lech vao trong mm 0..15>; gui 5 so (web cu) = giu nguyen 3 o moi
    if(count==5){args[5]=Fence::extraMs;args[6]=Fence::innerPwm;args[7]=Fence::shiftMm;}
    if(!fenceValid2(args[0],args[1],args[2],args[3],args[4],args[5],args[6],args[7])){response(id,op,"Bat/tat 0/1, lui 0..3000 ms, PWM 35..80, vong cung 0..6000 ms, lui them 0..3000 ms, banh trong 0..80, lech 0..15 mm",false);return;}
    if(running){response(id,op,"Dung xe truoc khi luu",false);return;}
    response(id,op,saveFence(args[0]!=0,(uint16_t)args[1],(uint8_t)args[2],(uint16_t)args[3],args[4]!=0,(uint16_t)args[5],(uint8_t)args[6],(uint8_t)args[7])?nullptr:"Ghi Flash loi",true);return;}
  if(strcmp(op,"MULTI")==0&&count>=3&&count<=5){   // v6.22: @id MULTI <bat 0/1> <vat hep nhat mm> <khe nho nhat mm> [<vat rong nhat mm>] [<chay cham % 0/25..100>]
    float wmax=count>=4?args[3]:(float)Pi::wMaxMm,slow=count>=5?args[4]:(float)Pi::slowPct;
    if(!multiValid(args[0],args[1],args[2],wmax,slow)){response(id,op,"Bat/tat 0/1, vat hep 15..150, khe 20..200, vat rong >= vat hep..250 mm, cham 0 hoac 25..100 %",false);return;}
    if(running){response(id,op,"Dung xe truoc khi luu",false);return;}
    response(id,op,saveMulti(args[0]!=0,(uint16_t)args[1],(uint16_t)args[2],(uint16_t)wmax,(uint8_t)slow)?nullptr:"Ghi Flash loi",true);return;}
  if(strcmp(op,"SPEED")==0&&count==3){   // v6.24: @id SPEED <nen> <Kp> <Kd> = toc do VONG 1 (tu dong); cac o khac lay tu PID
    Settings::Speed1 v;v.base=args[0];v.kp=args[1];v.kd=args[2];
    if(!Settings::valid1(v)){response(id,op,"SPEED <nen 20..255 nguyen> <Kp 0..100> <Kd 0..5>",false);return;}
    if(v.base>pid.maximum){response(id,op,"Nen vong 1 > PWM toi da trong PID",false);return;}
    if(running){response(id,op,"Dung xe truoc khi luu",false);return;}
    response(id,op,saveSpeed1(v)?nullptr:"Ghi Flash loi",true);return;}
  if(strcmp(op,"SKIP")==0&&count==1){   // v6.30: @id SKIP <0 kiem rac moi doan (nhu cu) / 1 bo kiem o buoc lo trinh di lai duong cu>
    if(args[0]!=0&&args[0]!=1){response(id,op,"SKIP 0 (tat) / 1 (bat)",false);return;}
    if(running){response(id,op,"Dung xe truoc khi luu",false);return;}
    response(id,op,saveSkip(args[0]!=0)?nullptr:"Ghi Flash loi",true);return;}
  if(strcmp(op,"AUTO")==0&&count==1){   // v6.21f: @id AUTO <1 vong 1: tu chay tiep sau khi kiem mau / 0 vong 2: rac do cho RUN, khong do tu di (v6.23)>
    if(PiCfg::ROUND){response(id,op,PiCfg::ROUND==1?"Ban VONG 1 co dinh - muon vong 2 thi nap ban VONG 2":"Ban VONG 2 co dinh - muon vong 1 thi nap ban VONG 1",false);return;}   // v6.23
    if(args[0]!=0&&args[0]!=1){response(id,op,"AUTO 0 (vong 2) / 1 (vong 1)",false);return;}
    if(running){response(id,op,"Dung xe truoc khi luu",false);return;}
    response(id,op,saveAuto(args[0]!=0)?nullptr:"Ghi Flash loi",true);return;}
  if(strcmp(op,"TRASH")==0&&!count){   // v6.9e: thu bao rac nhu khi Pi gui TRASH_STOP
    response(id,op,Pi::trash(millis())?nullptr:"Dang bao rac hoac trong 2 s khoa sau lan truoc",false);return;}
  if(strcmp(op,"SET")!=0||(count!=6&&count!=8&&count!=9&&count!=11)){response(id,op,"Lenh khong hop le",false);return;}
  Settings::Pid next=pid;next.kp=args[0];next.ki=args[1];next.kd=args[2];next.base=args[3];next.maximum=args[4];
  if(args[5]!=0&&args[5]!=1){response(id,op,"Nhanh T sai",false);return;}next.leftAtT=(uint32_t)args[5];
  next.probe=count>=8?args[6]:fminf(next.probe,next.maximum);
  next.turn=count>=8?args[7]:fminf(next.turn,next.maximum);
  if(count>=9){
    if(args[8]<0||args[8]>4||args[8]!=floorf(args[8])){response(id,op,"Giao lo sai",false);return;}
    next.junctionPolicy=(uint32_t)args[8];
  }
  if(count==11){ // v6.9b: them vong cung khi quat + chay them khi ve dich (lenh 9 so cu giu nguyen 2 gia tri nay)
    if(args[9]<0||args[9]>2000||args[9]!=floorf(args[9])){response(id,op,"Vong cung quat sai (0..2000 ms)",false);return;}
    if(args[10]<0||args[10]>3000||args[10]!=floorf(args[10])){response(id,op,"Chay them ve dich sai (0..3000 ms)",false);return;}
    next.arcMs=(uint32_t)args[9];next.finishMs=(uint32_t)args[10];
  }
  if(!Settings::valid(next)){response(id,op,"PID/PWM ngoai gioi han",false);return;}
  if(running||line.calibration==Robot::CAL_RUNNING||millis()-stoppedAt<300||(motorFresh()&&(motor.flags&Robot::ALLOW_RUN))){response(id,op,"Dung xe va cho 0.3s truoc khi luu PID",false);return;}
  Settings::Stored b;b.pid=next;b.crc=Robot::crc16((const uint8_t*)&b,offsetof(Settings::Stored,crc));
  if(!prefsReady||prefs.putBytes("pid",&b,sizeof(b))!=sizeof(b)){response(id,op,"Ghi Flash loi, giu PID cu",false);return;}
  applyPid(next);pidSaved=true;pidOld=false;response(id,op,nullptr,true);
}
void readConsole(){
  static char text[192];static uint8_t used=0;static bool overflow=false;uint8_t budget=96;
  while(Console.available()&&budget--){
    char c=(char)Console.read();
    if(c=='\n'||c=='\r'){
      if(used){text[used]='\0';if(!overflow)usbCommand(text);used=0;overflow=false;return;}
    }else if(used<sizeof(text)-1)text[used++]=c;else overflow=true;
  }
}
