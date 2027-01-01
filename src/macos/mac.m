#import <Cocoa/Cocoa.h>
#import <CoreAudio/CoreAudio.h>
#import <AudioToolbox/AudioToolbox.h>
#import <AVFoundation/AVFoundation.h>
#include "../engine/engine.h"
#include "../engine/verify.h"
#include "../engine/probe.h"
static Engine dsp;
static AudioQueueRef aqIn,aqOut;
static _Atomic int active,fault;
static void capture(void *data,AudioQueueRef q,AudioQueueBufferRef b,const AudioTimeStamp *t,UInt32 n,const AudioStreamPacketDescription *p){
 if(!atomic_load(&active))return;
 push(&dsp,(const float*)b->mAudioData,b->mAudioDataByteSize/8);
 if(AudioQueueEnqueueBuffer(q,b,0,NULL))atomic_store(&fault,1);
}
static void playback(void *data,AudioQueueRef q,AudioQueueBufferRef b){
 if(!atomic_load(&active))return;
 pull(&dsp,(float*)b->mAudioData,480);
 b->mAudioDataByteSize=3840;
 if(AudioQueueEnqueueBuffer(q,b,0,NULL))atomic_store(&fault,1);
}
static void finish(void){
 active=0;
 if(aqIn){AudioQueueStop(aqIn,true);AudioQueueDispose(aqIn,true);aqIn=NULL;}
 if(aqOut){AudioQueueStop(aqOut,true);AudioQueueDispose(aqOut,true);aqOut=NULL;}
}
static OSStatus connectQueues(NSString *from,NSString *to){
 if(!from||!to||[from isEqualToString:to])return -50;
 CFStringRef a=(__bridge CFStringRef)from,b=(__bridge CFStringRef)to;
 AudioStreamBasicDescription fmt={RATE,kAudioFormatLinearPCM,kAudioFormatFlagsNativeFloatPacked,8,1,8,2,32,0};
 OSStatus rc;flushAudio(&dsp);fault=0;
 #define CHECK(x) do{rc=(x);if(rc){finish();return rc;}}while(0)
 CHECK(AudioQueueNewInput(&fmt,capture,NULL,NULL,NULL,0,&aqIn));
 CHECK(AudioQueueSetProperty(aqIn,kAudioQueueProperty_CurrentDevice,&a,sizeof a));
 CHECK(AudioQueueNewOutput(&fmt,playback,NULL,NULL,NULL,0,&aqOut));
 CHECK(AudioQueueSetProperty(aqOut,kAudioQueueProperty_CurrentDevice,&b,sizeof b));
 for(int i=0;i<3;i++){
  AudioQueueBufferRef x,y;
  CHECK(AudioQueueAllocateBuffer(aqIn,3840,&x));
  CHECK(AudioQueueAllocateBuffer(aqOut,3840,&y));
  CHECK(AudioQueueEnqueueBuffer(aqIn,x,0,NULL));
  memset(y->mAudioData,0,3840);y->mAudioDataByteSize=3840;
  CHECK(AudioQueueEnqueueBuffer(aqOut,y,0,NULL));
 }
 active=1;CHECK(AudioQueueStart(aqIn,NULL));CHECK(AudioQueueStart(aqOut,NULL));return 0;
}
static NSString *deviceString(AudioDeviceID d,AudioObjectPropertySelector property){
 AudioObjectPropertyAddress a={property,kAudioObjectPropertyScopeGlobal,kAudioObjectPropertyElementMain};
 CFStringRef s=NULL;UInt32 size=sizeof s;
 if(AudioObjectGetPropertyData(d,&a,0,NULL,&size,&s))return nil;
 return CFBridgingRelease(s);
}
static BOOL streams(AudioDeviceID d,AudioObjectPropertyScope scope){
 AudioObjectPropertyAddress a={kAudioDevicePropertyStreams,scope,kAudioObjectPropertyElementMain};
 UInt32 size=0;return !AudioObjectGetPropertyDataSize(d,&a,0,NULL,&size)&&size>0;
}
@interface Velora : NSObject<NSApplicationDelegate>{
 NSWindow *window;
 NSPopUpButton *source,*sink,*models,*modeMenu;
 NSButton *effects[5];
 NSButton *start,*refresh,*matchBox,*autoBox;
 NSTextField *detected;
 NSTextField *status,*values[6];
 NSSlider *sliders[6];
 NSProgressIndicator *meter;
}
@end
@implementation Velora
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app{return YES;}
-(void)applicationWillTerminate:(NSNotification*)n{finish();}
-(NSTextField*)label:(NSString*)text x:(int)x y:(int)y width:(int)w{
 NSTextField *f=[NSTextField labelWithString:text];f.frame=NSMakeRect(x,y,w,23);[window.contentView addSubview:f];return f;
}
-(NSPopUpButton*)menu:(int)y width:(int)w{
 NSPopUpButton *p=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(125,y,w,28) pullsDown:NO];[window.contentView addSubview:p];return p;
}
-(NSButton*)button:(NSString*)name action:(SEL)act x:(int)x y:(int)y{
 NSButton *b=[NSButton buttonWithTitle:name target:self action:act];b.frame=NSMakeRect(x,y,130,32);[window.contentView addSubview:b];return b;
}
-(void)identify:(id)sender{
 if(autoBox.state!=NSControlStateValueOn){detected.stringValue=@"수동 설정 유지";return;}
 if(!sink.selectedItem){detected.stringValue=@"출력 장치 없음";return;}
 int mode=recognize(sink.selectedItem.title.UTF8String,0);
 [modeMenu selectItemAtIndex:mode-1];
 [self adjust:nil];
 detected.stringValue=[NSString stringWithUTF8String:veloraDeviceTypeNames[mode]];
}
-(void)scan:(id)sender{
 [source removeAllItems];[sink removeAllItems];
 AudioObjectPropertyAddress a={kAudioHardwarePropertyDevices,kAudioObjectPropertyScopeGlobal,kAudioObjectPropertyElementMain};
 UInt32 bytes=0;AudioObjectGetPropertyDataSize(kAudioObjectSystemObject,&a,0,NULL,&bytes);
 AudioDeviceID *ids=calloc(1,bytes);
 if(ids&&!AudioObjectGetPropertyData(kAudioObjectSystemObject,&a,0,NULL,&bytes,ids)){
  for(unsigned i=0;i<bytes/sizeof(*ids);i++){
   NSString *name=deviceString(ids[i],kAudioObjectPropertyName),*uid=deviceString(ids[i],kAudioDevicePropertyDeviceUID);
   if(!uid||!name)continue;
   BOOL black=[name localizedCaseInsensitiveContainsString:@"BlackHole"];
   if(black&&(![name localizedCaseInsensitiveContainsString:@"2ch"]||!streams(ids[i],kAudioDevicePropertyScopeInput)))continue;
   if(!black&&!streams(ids[i],kAudioDevicePropertyScopeOutput))continue;
   NSPopUpButton *menu=black?source:sink;
   NSMenuItem *item=[[NSMenuItem alloc]initWithTitle:name action:NULL keyEquivalent:@""];
   item.representedObject=uid;[menu.menu addItem:item];
  }
 }
 free(ids);if(source.numberOfItems)[source selectItemAtIndex:0];if(sink.numberOfItems)[sink selectItemAtIndex:0];
 [self identify:nil];start.enabled=source.numberOfItems>0&&sink.numberOfItems>0;
 status.stringValue=start.enabled?@"준비됨  ·  실제 출력 장치를 확인하세요.":@"BlackHole 2ch와 실제 출력 장치가 필요합니다.";
}
-(void)compare:(NSButton*)sender{
 dsp.compareDry=!dsp.compareDry;
 sender.title=dsp.compareDry?@"벨로라 듣기":@"원음 듣기";
}
-(void)loadEQ:(id)sender{
 NSOpenPanel *panel=[NSOpenPanel openPanel];
 if([panel runModal]!=NSModalResponseOK)return;
 FILE *f=fopen(panel.URL.fileSystemRepresentation,"rb");
 Settings s;
 int ok=f&&importSettings(f,&s);
 if(f)fclose(f);
 if(!ok){
  NSAlert *alert=[NSAlert new];alert.messageText=@"지원하는 EQ 또는 벨로라 설정 파일을 선택하세요.";[alert runModal];return;
 }
 if(s.preset==CUSTOM){
  publishEQ(&dsp,s.eq);
  if(models.numberOfItems==CUSTOM)[models addItemWithTitle:@"Custom EQ"];
 }
 [models selectItemAtIndex:s.preset];
 for(int i=0;i<5;i++)sliders[i].intValue=s.tone[i];
 sliders[5].intValue=s.strength;
 effects[0].state=s.cues?NSControlStateValueOn:NSControlStateValueOff;
 for(int i=1;i<5;i++)effects[i].state=(!s.cues||(s.cues&(1<<(i-1))))?NSControlStateValueOn:NSControlStateValueOff;
 matchBox.state=s.automatic?NSControlStateValueOn:NSControlStateValueOff;
 [self adjust:nil];
}
-(void)saveEQ:(id)sender{
 NSSavePanel *panel=[NSSavePanel savePanel];panel.nameFieldStringValue=@"Velora.txt";
 if([panel runModal]!=NSModalResponseOK)return;
 FILE *f=fopen(panel.URL.fileSystemRepresentation,"wb");
 Settings s=snapshot(&dsp);
 int ok=exportSettings(f,&s);
 if(f&&fclose(f))ok=0;
 if(!ok){NSAlert *alert=[NSAlert new];alert.messageText=@"저장 실패";[alert runModal];}
}
-(void)adjust:(id)sender{
 if(sender==modeMenu){autoBox.state=NSControlStateValueOff;detected.stringValue=@"수동 설정 유지";}
 dsp.mode=(int)modeMenu.indexOfSelectedItem+1;int range=3;
 dsp.preset=(int)models.indexOfSelectedItem;
 for(int i=0;i<3;i++){sliders[i].minValue=-range;sliders[i].maxValue=range;}
 for(int i=0;i<6;i++){int v=sliders[i].intValue;if(i==5)dsp.strength=v;else dsp.knob[i]=v;values[i].stringValue=i==5?[NSString stringWithFormat:@"%d %%",v]:[NSString stringWithFormat:@"%+d %@",v,i==4?@"%":@"dB"];}
 int mask=0;
 for(int i=0;i<5;i++){
  if(effects[i].state==NSControlStateValueOn)mask|=1<<i;
  effects[i].enabled=dsp.preset!=STUDIO&&(!i||(mask&1));
 }
 dsp.cues=(mask&1)?mask>>1:0;
 dsp.automatic=matchBox.state==NSControlStateValueOn;
}
-(void)reset:(id)sender{
 for(int i=0;i<6;i++)sliders[i].intValue=i==5?100:0;
 for(int i=0;i<5;i++)effects[i].state=NSControlStateValueOn;
 matchBox.state=NSControlStateValueOn;[models selectItemAtIndex:0];[self adjust:nil];autoBox.state=NSControlStateValueOn;[self identify:nil];
}
-(void)toggle:(id)sender{
 if(active){finish();status.stringValue=@"정지됨  ·  시스템 출력을 원래 장치로 돌려주세요.";meter.doubleValue=0;}
 else{
  AVAuthorizationStatus auth=[AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio];
  if(auth==AVAuthorizationStatusNotDetermined){
   start.enabled=NO;
   [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL ok){
    dispatch_async(dispatch_get_main_queue(),^{self->start.enabled=YES;self->status.stringValue=ok?@"권한 허용됨 · 시작을 다시 누르세요.":@"시스템 설정에서 오디오 입력 권한을 확인하세요.";});
   }];return;
  }
  if(auth!=AVAuthorizationStatusAuthorized){status.stringValue=@"시스템 설정에서 마이크 권한을 허용하세요.";return;}
  OSStatus err=connectQueues(source.selectedItem.representedObject,sink.selectedItem.representedObject);
  if(err)status.stringValue=[NSString stringWithFormat:@"장치 연결 실패 (%d) · 48 kHz 스테레오 설정을 확인하세요.",(int)err];
 }
 start.title=active?@"정지":@"시작";source.enabled=sink.enabled=refresh.enabled=!active;
}
-(void)update:(NSTimer*)timer{
 if(!active)return;
 if(fault){[self toggle:nil];status.stringValue=@"오디오 장치 오류 · 새로 고침 후 다시 시작하세요.";return;}
 meter.doubleValue=atomic_load(&dsp.peak);status.stringValue=[NSString stringWithFormat:@"48 kHz · 음량 보상 %+.1f dB · 재동기화 %d회",atomic_load(&dsp.matchTenths)/10.,atomic_load(&dsp.glitch)];
}
-(void)applicationDidFinishLaunching:(NSNotification*)n{
 init(&dsp);
 window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,600,636) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
 window.releasedWhenClosed=NO;window.title=vectorMode?@"VELORA   /   Blood 4.0   Beta 3   ·   NEON":@"VELORA   /   Blood 4.0   Beta 3   ·   기본";
 [self label:@"VELORA" x:24 y:592 width:95];modeMenu=[self menu:590 width:450];
 [modeMenu addItemsWithTitles:@[@"Blood 4.0 · 스피커",@"Blood 4.0 · 노트북",@"Blood 4.0 · 이어폰",@"Blood 4.0 · 헤드폰"]];
 [modeMenu selectItemAtIndex:0];
 NSArray *titles=@[@"추가 효과",@"공간감",@"악기 분리감",@"저음 질감",@"보컬 입체감"];
 for(int i=0;i<5;i++){
  effects[i]=[NSButton checkboxWithTitle:titles[i] target:self action:@selector(adjust:)];
  effects[i].frame=NSMakeRect(24+i*111,550,111,26);
  [window.contentView addSubview:effects[i]];
 }
 modeMenu.target=self;modeMenu.action=@selector(adjust:);
 [self label:@"가상 입력" x:24 y:512 width:95];source=[self menu:510 width:315];refresh=[self button:@"새로 고침" action:@selector(scan:) x:447 y:509];
 [self label:@"듣는 장치" x:24 y:475 width:95];sink=[self menu:473 width:450];
 sink.target=self;sink.action=@selector(identify:);
 autoBox=[NSButton checkboxWithTitle:@"출력 장치 자동 인식" target:self action:@selector(identify:)];
 autoBox.frame=NSMakeRect(24,428,195,26);[window.contentView addSubview:autoBox];
 detected=[self label:@"" x:228 y:429 width:346];
 [self button:@"원음 듣기" action:@selector(compare:) x:24 y:380];
 [self button:@"EQ 불러오기" action:@selector(loadEQ:) x:305 y:380];
 [self button:@"설정 저장" action:@selector(saveEQ:) x:445 y:380];
 [self label:@"프리셋" x:24 y:346 width:95];models=[self menu:344 width:450];for(int i=0;i<CUSTOM;i++)[models addItemWithTitle:[NSString stringWithUTF8String:presetNames[i]]];
 models.target=self;models.action=@selector(adjust:);
 NSArray *labels=@[@"저음",@"중음",@"고음",@"출력",@"좌우 폭",@"보정 강도"];
 for(int i=0;i<6;i++){
  int y=308-(i==5?0:i+1)*36;[self label:labels[i] x:24 y:y width:95];
  sliders[i]=[NSSlider sliderWithValue:(i==5?100:0) minValue:(i==5?0:i==4?-50:i==3?-24:-6) maxValue:(i==5?200:i==4?50:i==3?0:6) target:self action:@selector(adjust:)];
  sliders[i].frame=NSMakeRect(125,y,360,25);[window.contentView addSubview:sliders[i]];
  values[i]=[self label:@"" x:501 y:y width:80];
 }
 meter=[[NSProgressIndicator alloc]initWithFrame:NSMakeRect(24,105,550,13)];meter.indeterminate=NO;meter.maxValue=1000;[window.contentView addSubview:meter];
 status=[self label:@"" x:24 y:67 width:550];[self button:@"보정 초기화" action:@selector(reset:) x:24 y:19];start=[self button:@"시작" action:@selector(toggle:) x:447 y:19];
 matchBox=[NSButton checkboxWithTitle:@"자동 음량 보상" target:self action:@selector(adjust:)];
 matchBox.frame=NSMakeRect(221,21,160,28);[window.contentView addSubview:matchBox];
 [self reset:nil];[self scan:nil];[NSTimer scheduledTimerWithTimeInterval:.1 target:self selector:@selector(update:) userInfo:nil repeats:YES];
 [window center];[window makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
}
@end
int main(int argc,char **argv){@autoreleasepool{
 int probe=argc>1&&!strcmp(argv[1],"--probe");
 int safe=argc>1&&!strcmp(argv[1],"--safe");
 setVectorMode(!safe&&compareEngines(probe,probe?stdout:NULL));
 if(probe){
  if(!vectorMode)return 35;
  return probeEngine(&dsp);
 }
 NSApplication *app=[NSApplication sharedApplication];[app setActivationPolicy:NSApplicationActivationPolicyRegular];
 __attribute__((objc_precise_lifetime)) Velora *delegate=[Velora new];app.delegate=delegate;[app run];return 0;
}}
