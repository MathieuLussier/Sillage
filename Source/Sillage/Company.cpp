#include "Company.h"
#include "Misc/Crc.h"
#include "HAL/FileManager.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "Common/UdpSocketBuilder.h"
#include "Misc/FileHelper.h"
#include "Misc/Compression.h"
#include "eos_sdk.h"
#include "eos_connect.h"
#include "eos_p2p.h"
#include "eos_lobby.h"

namespace company
{
constexpr int PayloadBytes=1080, MaxBytes=64000, Version=20371;
enum Type : uint32 { Input=1, Frame, Left, Full, Incompatible, Clock, Started, Closed, Defeat, Reserved };
struct Header
{
    uint32 marker=0x53474C45,version=Version,kind=0,seq=0;
    FGuid room;
    uint32 offset=0,bytes=0;
};
struct Command
{
    FGuid id;
    int64 utc=0;
    ANSICHAR name[16]{};
    int pilot=0,flags=0;
    uint32 cast=0,dash=0;
    flight::V move{},target{};
    uint32 round=0;
    int choice=-1;
    uint32 skill=0,ping=0,epoch=0;
    flight::V marker{};
    flight::Loadout gear;
    int latency=0;
    flight::Training kit;
    int charm=0;
    uint32 rulesRevision=0;
    uint32 tuneSerial=0,tuneAction=0;
    flight::Imprint imprint;
    haven::Rehearsal practice;
    uint32 lootOrder=0;
    uint32 copies[flight::Slots]{},mastery=0;
    uint32 halt=0; // chapter, ready bit, last personal receipt
    flight::Preparation proposal()const{
        flight::Preparation plan{kit,gear,imprint};
        FMemory::Memcpy(plan.copies,copies,sizeof(copies));
        plan.mastery=mastery;
        return plan;
    }
};
static_assert(sizeof(Command)==272&&offsetof(Command,practice)==220&&offsetof(Command,lootOrder)==236); // QA/Protocol.py
struct Status
{
    ANSICHAR name[16]{};
    int pilot=0,ready=0;
    sail::Avatar pose;
    flight::Training savedKit;
    int charm=0;
};
struct State
{
    FGuid session;
    int online=0,seat=0,playing=0,visible=0;
    uint32 round=0,ack=0,effectEnd=0;
    int participants=0,answered=0,selected=-1,automatic=0,secondsLeft=0;
    uint32 epoch=0,packet=0;
    int mode=0,finished=0,again=0,roster=0;
    int votes[3]{},tier=0,challenge=0;
    uint32 rulesRevision=0;
    flight::Score scores[4]{};
    flight::Rescue rescues[4]{};
    flight::V marker{};
    int pingOwner=-1;
    float pingTime=0;
    Status members[4];
    flight::Run run;
};
static_assert(sizeof(State)<MaxBytes && sizeof(Header)+PayloadBytes<=EOS_P2P_MAX_PACKET_SIZE);
struct Endpoint
{
    TSharedPtr<FInternetAddr> address;
    EOS_ProductUserId uid=nullptr;
    FGuid route;
    bool operator==(const Endpoint& other)const{
        return uid?uid==other.uid:address&&other.address&&*address==*other.address;
    }
};
struct Member
{
    Endpoint endpoint;
    Command cmd;
    haven::Visitor visitor;
    double last=0,lastTune=-1;
    uint32 seq=0,frames=0;
};
struct Assembly
{
    uint8 data[MaxBytes];
    uint8 parity[PayloadBytes];
    bool redundant=false;
    uint32 seq=0,size=0;
    uint64 bits=0;
};
bool validName(const ANSICHAR* n){
    if(!*n || n[15])return false;
    for(;*n;++n)if(!(*n>='a'&&*n<='z')&&!(*n>='A'&&*n<='Z')&&!(*n>='0'&&*n<='9')&&*n!='_')return false;
    return true;
}
bool point(flight::V p){return FMath::Abs(p.x)<=1000&&FMath::Abs(p.y)<=1000;}
bool validState(const State& data){
    if(!data.session.IsValid()||data.seat<1||data.seat>3||data.online<1||data.online>15||
       !(data.online&1)||!(data.online&(1<<data.seat))||data.playing<0||data.playing>1)return false;
    if(data.participants<0||data.participants>15||(data.participants&~data.online)||data.answered<0||data.answered>15||data.selected< -1||data.selected>2||
       data.automatic<0||data.automatic>15||data.secondsLeft<0||data.secondsLeft>flight::PickSeconds||data.challenge<0||data.challenge>3||data.tier<0||data.tier>3)return false;
    for(auto& h:data.members){
        auto& a=h.pose;
        if((h.name[0]&&!validName(h.name))||h.pilot<0||h.pilot>=flight::NPilots||a.pilot<0||a.pilot>=flight::NPilots||
           a.weapon<0||a.weapon>=flight::Aegis||a.armour<0||a.armour>=flight::Mend||
           a.ticks<0||a.ticks>flight::Powers[a.pilot].ticks||!point(a.p)||!point(a.focus)||!point(a.velocity)||!point(a.dir)||
           !(a.hp>=0&&a.hp<=a.max&&a.max<1000&&a.radius>=0&&a.radius<100&&a.dash>=0&&a.dash<=1&&a.flash>=0&&a.flash<10&&
             a.shield>=0&&a.shield<=70&&a.invuln>=0&&a.invuln<=1000))return false;
    }
    if(data.mode<0||data.mode>2||data.pingOwner< -1||data.pingOwner>3||!point(data.marker)||
       !(data.pingTime>=0&&data.pingTime<=4)||data.roster<0||data.roster>15)return false;
    for(int i=0;i<4;++i){
        const auto& a=data.members[i].pose;
        if(!(a.reload>=-.02f&&a.reload<=120)||!(a.aura>=0&&a.aura<=4)||a.elements<0||a.elements>7||a.shotTraits<0||a.shotTraits>7||a.burning>1)return false;
        if(a.longDodge>1||a.nextBeat>flight::TwinAxe||
           (a.feast&&(a.pilot!=5||(a.feast!=6&&a.feast!=8))))return false;
        if(!(a.blessed>=0&&a.blessed<=8)||data.members[i].charm<0||data.members[i].charm>flight::TrophyCount||!flight::valid(a.gear)||!flight::validTraining(data.members[i].savedKit))return false;
        for(auto& pet:a.skill.minions)if(!point(pet.p)||!point(pet.dir)||!(pet.life>=0&&pet.life<=18&&pet.wait>=0&&pet.wait<=1))return false;
        auto& score=data.scores[i];
        const auto& down=data.rescues[i];
        if(!(score.damage>=0&&score.damage<=1e15f&&score.heals>=0&&score.heals<=1e12f&&score.best>=0&&score.best<=1e12f
          &&down.time>=0&&down.time<=31&&down.progress>=0&&down.progress<=2&&down.helper>=-1&&down.helper<4))return false;
    }
    const auto& r=data.run;
    if(!data.playing)return data.mode!=2||r.imprint.sound(data.members[data.seat].pose.gear);
    if(r.campaign.chapter&&(r.campaign.id!=flight::CampaignId{data.session.A,data.session.B,data.session.C,data.session.D}||
       r.act.seat!=data.seat||r.campaign.roster!=data.roster))return false;
    if(!flight::valid(r)||r.rules.challenge!=data.challenge||uint32(r.nFx)>data.effectEnd||r.wave>100000||r.level>100000||r.pilot!=data.members[data.seat].pilot)return false;
    for(int i=0;i<r.nFx;++i){
        const auto& f=r.fx[i];
        if(f.kind<0||f.kind>flight::Supplement||!point(f.p)||!(FMath::Abs(f.value)<1.e7f))return false;
        if(f.kind==flight::Kill||f.kind==flight::Major){
            if(!(f.c.x>=0&&f.c.x<=33&&f.c.y>=0&&f.c.y<=16777215.f&&f.c.y==float(int(f.c.y))))return false;
        }else if(!point(f.c))return false;
        if(!flight::validNumber(f))return false;
        if(!flight::impactNumber(f)&&!point(f.b))return false;
    }
    return true;
}
}
void sail::LogTrial(const flight::Run& run,const FString& checkpoint){
    const auto& t=run.survey;
    const FString record=FString::Printf(TEXT("%s seed=%u tick=%d revision=%u seat=%d enabled=%d hp=%d boss=%d damage=%d frequency=%d patrol=%d kills=%d level=%d alive=%d\n"),
        *FDateTime::UtcNow().ToIso8601(),run.seed,run.tick,t.revision,t.actor+1,int(t.enabled),
        t.factor[0],t.factor[1],t.factor[2],t.factor[3],t.factor[4],run.kills,run.level,run.nEnemies);
    const auto folder=FPaths::GetPath(checkpoint);
    FFileHelper::SaveStringToFile(record,*(folder/TEXT("Playtest.log")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
        &IFileManager::Get(),FILEWRITE_Append);
}
using namespace company;
#include "Timeline.inl"
#include "Directory.inl"
#include "Checkpoint.inl"
#include "HostTrial.inl"
struct FWire
{
    bool server=false,fr=false,live=false,playing=false;
    FGuid room;
    FDirectory directory;
    bool browsing=false;
    double retireAt=0;
    FString name,problem,code;
    ISocketSubsystem* sockets=nullptr;
    FSocket* udp=nullptr;
    EOS_HPlatform platform=nullptr;
    EOS_HConnect auth=nullptr;
    EOS_HP2P p2p=nullptr;
    EOS_ProductUserId user=nullptr;
    EOS_P2P_SocketId channel{};
    EOS_NotificationId invite=EOS_INVALID_NOTIFICATIONID,renew=EOS_INVALID_NOTIFICATIONID;
    Endpoint host;
    Member peers[4];
    uint32 owners[4]{};
    int acknowledged[4]{};
    Command mine;
    int mask=0;
    uint32 sent=0,received=0,repaired=0;
    double opened=0,lastFrame=0,nextSend=0,endTime=0;
    float acc=0;
    flight::ChoiceClock council;
    double deadline=0;
    FString checkpoint;
    TUniquePtr<CompanySave> restore;
    bool saving=false,writeFailed=false,retired=false;
    double nextSave=0;
    double commandTime[128]{},lastPing[4]{};
    float lossRate=0;
    uint32 lastPacket=0;
    flight::Team team;
    State state;
    Playback playback;
    uint8 packed[MaxBytes];
    Assembly chunks[4];
    ~FWire(){
        if(udp)sockets->DestroySocket(udp);
        if(platform){
            directory.release();
            if(invite!=EOS_INVALID_NOTIFICATIONID)EOS_P2P_RemoveNotifyPeerConnectionRequest(p2p,invite);
            if(renew!=EOS_INVALID_NOTIFICATIONID)EOS_Connect_RemoveNotifyAuthExpiration(auth,renew);
            EOS_Platform_Release(platform);
        }
    }
    void fail(const TCHAR* en,const TCHAR* french){problem=fr?french:en;}
    void eosError(EOS_EResult result){
        fail(TEXT("Epic connection failed. Check time and network. "),TEXT("Échec Epic. Vérifie l’heure et le réseau. "));
        problem+=ANSI_TO_TCHAR(EOS_EResult_ToString(result));
    }
    void connected(EOS_ProductUserId id){
        if(user){if(user!=id)fail(TEXT("Epic user changed."),TEXT("Identité Epic modifiée."));return;}
        user=id;
        if(!user||user==host.uid){fail(TEXT("Use a second PC."),TEXT("Utilise un autre PC."));return;}
        EOS_P2P_SetRelayControlOptions relay{EOS_P2P_SETRELAYCONTROL_API_LATEST,EOS_ERelayControl::EOS_RC_ForceRelays};
        auto result=EOS_P2P_SetRelayControl(p2p,&relay);
        if(result!=EOS_EResult::EOS_Success){eosError(result);return;}
        directory.user=user;
        if(browsing){live=true;directory.find();return;}
        channel.ApiVersion=EOS_P2P_SOCKETID_API_LATEST;
        FCStringAnsi::Strncpy(channel.SocketName,TCHAR_TO_ANSI(*room.ToString().Left(30)),sizeof(channel.SocketName));
        EOS_P2P_AddNotifyPeerConnectionRequestOptions o{EOS_P2P_ADDNOTIFYPEERCONNECTIONREQUEST_API_LATEST,user,server?nullptr:&channel};
        invite=EOS_P2P_AddNotifyPeerConnectionRequest(p2p,&o,this,[](const EOS_P2P_OnIncomingConnectionRequestInfo* c){
            auto& w=*static_cast<FWire*>(c->ClientData);
            bool allow=!FCStringAnsi::Strcmp(c->SocketId->SocketName,w.channel.SocketName);
            if(w.server){
                auto matches=[&](FGuid token){
                    return token.IsValid()&&!FCStringAnsi::Strcmp(c->SocketId->SocketName,TCHAR_TO_ANSI(*token.ToString().Left(30)));
                };
                allow|=matches(w.directory.ticket);
                for(int i=1;i<4;++i)if(w.peers[i].endpoint.uid==c->RemoteUserId)allow|=matches(w.peers[i].endpoint.route);
            }
            if((w.server||w.host.uid==c->RemoteUserId)&&allow){
                EOS_P2P_AcceptConnectionOptions a{EOS_P2P_ACCEPTCONNECTION_API_LATEST,w.user,c->RemoteUserId,c->SocketId};
                EOS_P2P_AcceptConnection(w.p2p,&a);
            }
        });
        EOS_Connect_AddNotifyAuthExpirationOptions a{EOS_CONNECT_ADDNOTIFYAUTHEXPIRATION_API_LATEST};
        renew=EOS_Connect_AddNotifyAuthExpiration(auth,&a,this,[](const EOS_Connect_AuthExpirationCallbackInfo* c){
            static_cast<FWire*>(c->ClientData)->login();
        });
        if(invite==EOS_INVALID_NOTIFICATIONID){fail(TEXT("Epic P2P unavailable."),TEXT("P2P Epic indisponible."));return;}
        if(server){
            char idText[EOS_PRODUCTUSERID_MAX_LENGTH+1]{};int32 size=sizeof(idText);
            EOS_ProductUserId_ToString(user,idText,&size);
            code=FString(ANSI_TO_TCHAR(idText))+TEXT("/")+room.ToString();
        }
        live=true;
    }
    void login(){
        EOS_Connect_Credentials cred{EOS_CONNECT_CREDENTIALS_API_LATEST,nullptr,EOS_EExternalCredentialType::EOS_ECT_DEVICEID_ACCESS_TOKEN};
        FTCHARToUTF8 nick(*name);
        EOS_Connect_UserLoginInfo info{EOS_CONNECT_USERLOGININFO_API_LATEST,nick.Get(),nullptr};
        EOS_Connect_LoginOptions options{EOS_CONNECT_LOGIN_API_LATEST,&cred,&info};
        EOS_Connect_Login(auth,&options,this,[](const EOS_Connect_LoginCallbackInfo* c){
            auto& w=*static_cast<FWire*>(c->ClientData);
            if(c->ResultCode==EOS_EResult::EOS_Success)w.connected(c->LocalUserId);
            else if(c->ResultCode==EOS_EResult::EOS_InvalidUser&&c->ContinuanceToken){
                EOS_Connect_CreateUserOptions create{EOS_CONNECT_CREATEUSER_API_LATEST,c->ContinuanceToken};
                EOS_Connect_CreateUser(w.auth,&create,&w,[](const EOS_Connect_CreateUserCallbackInfo* d){
                    auto& conn=*static_cast<FWire*>(d->ClientData);
                    if(d->ResultCode==EOS_EResult::EOS_Success)conn.connected(d->LocalUserId);
                    else conn.eosError(d->ResultCode);
                });
            }else w.eosError(c->ResultCode);
        });
    }
    void epic(const FString& addr){
        FString config;
        FFileHelper::LoadFileToString(config,*(FString(FPlatformProcess::BaseDir())/TEXT("SillageEOS.ini")));
        auto field=[&](FString key){
            FString before,after,line,tail;
            config.Split(key+TEXT("="),&before,&after);
            if(!after.Split(TEXT("\n"),&line,&tail))line=after;
            return line.TrimStartAndEnd();
        };
        const auto product=field(TEXT("ProductId")),sandbox=field(TEXT("SandboxId")),deploy=field(TEXT("DeploymentId")),
                   client=field(TEXT("ClientId")),secret=field(TEXT("ClientSecret"));
        if(product.IsEmpty()||sandbox.IsEmpty()||deploy.IsEmpty()||client.IsEmpty()||secret.IsEmpty()){
            fail(TEXT("Epic client missing from build. LAN is available."),TEXT("Client Epic absent de cette version. Réseau local disponible."));return;
        }
        // EOSSDK is delay-loaded. Unreal stages it in the engine binaries
        // directory, outside the Windows loader search path of the game.
        static void* sdk=FPlatformProcess::GetDllHandle(*FPaths::ConvertRelativePathToFull(
            FPaths::EngineDir()/TEXT("Binaries/Win64/EOSSDK-Win64-Shipping.dll")));
        if(!sdk){fail(TEXT("Epic DLL missing. Extract the entire ZIP."),TEXT("DLL Epic manquante. Extrais tout le ZIP."));return;}
        EOS_InitializeOptions init{};
        init.ApiVersion=EOS_INITIALIZE_API_LATEST;init.ProductName="Sillage";init.ProductVersion="2.0.0-alpha.37.3";
        auto result=EOS_Initialize(&init);
        if(result!=EOS_EResult::EOS_Success&&result!=EOS_EResult::EOS_AlreadyConfigured){eosError(result);return;}
        FTCHARToUTF8 p(*product),s(*sandbox),d(*deploy),i(*client),k(*secret);
        EOS_Platform_Options opts{};
        opts.ApiVersion=EOS_PLATFORM_OPTIONS_API_LATEST;
        opts.ProductId=p.Get();opts.SandboxId=s.Get();opts.DeploymentId=d.Get();
        opts.ClientCredentials={i.Get(),k.Get()};opts.Flags=EOS_PF_DISABLE_OVERLAY;
        platform=EOS_Platform_Create(&opts);
        if(!platform){fail(TEXT("Epic platform unavailable."),TEXT("Plateforme Epic indisponible."));return;}
        directory.api=EOS_Platform_GetLobbyInterface(platform);
        if(!server&&!browsing){
            host.uid=EOS_ProductUserId_FromString(TCHAR_TO_ANSI(*addr));
            if(!EOS_ProductUserId_IsValid(host.uid)){fail(TEXT("Invalid invite."),TEXT("Invitation invalide."));return;}
        }
        auth=EOS_Platform_GetConnectInterface(platform);
        p2p=EOS_Platform_GetP2PInterface(platform);
        EOS_Connect_CreateDeviceIdOptions dev{EOS_CONNECT_CREATEDEVICEID_API_LATEST,"Windows PC"};
        EOS_Connect_CreateDeviceId(auth,&dev,this,[](const EOS_Connect_CreateDeviceIdCallbackInfo* c){
            auto& w=*static_cast<FWire*>(c->ClientData);
            if(c->ResultCode==EOS_EResult::EOS_Success||c->ResultCode==EOS_EResult::EOS_DuplicateNotAllowed)w.login();
            else w.eosError(c->ResultCode);
        });
    }
    void lan(const FString& addr,bool test){
        sockets=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
        udp=FUdpSocketBuilder(TEXT("Sillage")).AsNonBlocking().BoundToPort(0).WithReceiveBufferSize(524288).Build();
        if(!udp){fail(TEXT("Could not open LAN socket."),TEXT("Réseau local indisponible."));return;}
        if(server){
            bool any=false;
            FString ip=test?TEXT("127.0.0.1"):sockets->GetLocalHostAddr(*GLog,any)->ToString(false);
            code=ip+FString::Printf(TEXT(":%d/"),udp->GetPortNo())+room.ToString();
        }else{
            host.address=sockets->CreateInternetAddr();
            bool ok=false;host.address->SetIp(*addr,ok);
            if(!ok||!host.address->GetPort()){fail(TEXT("Invalid LAN invite."),TEXT("Code local invalide."));return;}
        }
        live=true;
    }
    void send(const Endpoint& to,uint32 kind,const void* data=nullptr,uint32 length=0){
        if(!live)return;
        Header h;h.kind=kind;h.room=to.route.IsValid()?to.route:room;h.seq=++sent;h.bytes=length;
        auto transmit=[&](const uint8* payload,uint32 n){
            uint8 packet[sizeof(Header)+PayloadBytes];
            FMemory::Memcpy(packet,&h,sizeof(h));
            if(n)FMemory::Memcpy(packet+sizeof(h),payload,n);
            if(udp&&to.address){
                int32 wrote=0;udp->SendTo(packet,int32(sizeof(h)+n),wrote,*to.address);
            }else if(p2p&&to.uid){
                auto socketId=channel;
                if(to.route.IsValid())FCStringAnsi::Strncpy(socketId.SocketName,TCHAR_TO_ANSI(*to.route.ToString().Left(30)),sizeof(socketId.SocketName));
                EOS_P2P_SendPacketOptions o{EOS_P2P_SENDPACKET_API_LATEST,user,to.uid,&socketId,0,uint32(sizeof(h)+n),packet,EOS_TRUE,EOS_EPacketReliability::EOS_PR_UnreliableUnordered,EOS_FALSE};
                EOS_P2P_SendPacket(p2p,&o);
            }
        };
        // An XOR repair datagram avoids retransmission stalls on large frames.
        // Small frames need no extra traffic.
        const bool repair=kind==Frame&&length>2*PayloadBytes;
        uint8 parity[PayloadBytes]{};
        do{
            const uint32 n=FMath::Min<uint32>(PayloadBytes,length-h.offset);
            const auto* fragment=n?static_cast<const uint8*>(data)+h.offset:nullptr;
            transmit(fragment,n);
            if(repair)for(uint32 j=0;j<n;++j)parity[j]^=fragment[j];
            h.offset+=PayloadBytes;
        }while(h.offset<length);
        if(repair){h.offset=MAX_uint32;transmit(parity,PayloadBytes);}
    }
    void store(){
        if(!server||!playing||!saving||retired)return;
        auto data=MakeUnique<CompanySave>();
        data->session=state.session;data->team=team;data->roster=state.roster;
        data->finished=state.finished;
        if(state.finished&&team.world.campaign.cleared){
            int missing=0;
            for(int i=0;i<4;++i)if((state.roster&(1<<i))&&acknowledged[i]<team.world.campaign.cleared)missing|=1<<i;
            if(missing)data->finished=16|missing;
        }
        for(int i=0;i<4;++i){
            data->ids[i]=peers[i].cmd.id;
            data->users[i]=owners[i];
            data->team.controls[i]={};
        }
        writeFailed=!data->write(checkpoint);
        retired=data->finished==1&&!writeFailed;
    }
    int study=0;
    void launch(){
        int roster=mask,completed=0;
        for(int& n:acknowledged)n=0;
        if(restore){
            roster=restore->roster;
            completed=restore->finished?1:0;
            for(int i=0;i<4;++i){
                owners[i]=restore->users[i];
                if(roster&(1<<i))peers[i].cmd.id=restore->ids[i];
                if(completed&&!(restore->finished&(1<<i)))acknowledged[i]=restore->team.world.campaign.cleared;
            }
            team=restore->team;team.world.campaign.ready=0;study=flight::crossing(team.world.act);
            council={};state.session=restore->session;
            if(team.world.reward||team.world.route.choosing)deadline=FPlatformTime::Seconds()+(team.world.route.choosing?flight::RoadSeconds:flight::PickSeconds);
            for(int i=0;i<4;++i)peers[i].cmd.pilot=team.heroes[i].pilot;
            state.mode=team.world.route.active;state.tier=team.world.route.tier;state.challenge=team.world.rules.challenge;
            restore.Reset();
        }else{
            for(int i=0;i<4;++i)owners[i]=CompanySave::identity(peers[i].endpoint.uid);
            int ids[4]{};
            flight::Training kits[4]{};
            for(int i=0;i<4;++i)if(mask&(1<<i)){
                ids[i]=peers[i].cmd.pilot;
                kits[i]=peers[i].cmd.kit;
            }
            state.session=FGuid::NewGuid();
            team=flight::Team{};
            uint32 stageSeed=FMath::Max(1u,state.session.A);
            if(udp&&FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("Journey")))
                FParse::Value(FCommandLine::Get(),TEXT("JourneySeed="),stageSeed);
            const bool fenTest=udp&&FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&
                FParse::Param(FCommandLine::Get(),TEXT("FenTrial"));
            if(fenTest){
                flight::Act map{};map.terrain=0x6fed;
                for(uint32 candidate=1;candidate<=4096;++candidate){
                    map.plan=flight::fenPlan(candidate);
                    if(flight::encounterKind(map,0)==flight::DrownedBell){stageSeed=candidate;break;}
                }
            }
            team.begin(stageSeed,ids,kits);
            for(int i=0;i<4;++i){
                team.heroes[i].gear=peers[i].cmd.gear;team.heroes[i].imprint=peers[i].cmd.imprint;
                team.heroes[i].charm=peers[i].cmd.charm;
            }
            team.world.charm=team.heroes[0].charm;
            team.world.gear=team.heroes[0].gear;team.world.imprint=team.heroes[0].imprint;
            team.world.rules.challenge=state.challenge;
            if(FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("DraftProbe")))team.world.need=6.f;
            council={};deadline=0;
            if(FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("EffectsTrial"))){
                // Fixed controls travel through the real session, timeline and renderer.
                auto& w=team.world;
                for(int i=0;i<2;++i){
                    auto& h=team.heroes[i];
                    h.fire=30;h.gear={};h.imprint={};h.charm=0;
                }
                auto& h=team.heroes[0];
                h.p={};h.spec=2;
                // Silent Watch on the host is the sole Mark producer.
                // Without prior Shield it grants Shield instead. The Oracle's
                // Long Winter extends Chill and cannot supply both elements.
                h.gear.pieces[5]=uint16(6|(3<<6));
                h.shield=FParse::Param(FCommandLine::Get(),TEXT("WithoutShield"))?0.f:4.f;
                for(int j=0;j<3;++j)h.skill.minions[j]={{4.f,float(j-1)},{1,0},8,.95f};
                w=h;w.waveTime=1;w.spawn=30;w.stage=2;w.nEnemies=w.serial=3;w.waiting=flight::waveSize(w)-3;
                team.heroes[1].p={-3,0};
                // The aura flag is binary even when the owner's rank is higher.
                team.heroes[1].perks[30]=1;
                team.heroes[1].perks[45]=flight::MaxRank;
                team.heroes[1].line.ranks[3]=2;
                team.heroes[1].charm=7;
                for(int j=0;j<3;++j){
                    auto& target=w.enemies[j];
                    // The third chain target is outside the amulet and Crown.
                    target.p=j==2?flight::V{-8,1}:flight::V{4.f,j==1?7.f:0.f};
                    target.uid=j+1;target.warn=15;target.hp=target.maxHp=5000;
                }
            }
            if(state.mode==1&&!(FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&
               (FParse::Param(FCommandLine::Get(),TEXT("StoryRun"))||FParse::Param(FCommandLine::Get(),TEXT("FateTrial"))||FParse::Param(FCommandLine::Get(),TEXT("VaultTrial"))))){
                state.tier=state.challenge=0;
                flight::Preparation plans[4]{};
                for(int i=0;i<4;++i)if(mask&(1<<i))plans[i]=peers[i].cmd.proposal();
                const auto id=state.session;
                team.enterCampaign({id.A,id.B,id.C,id.D},mask,plans,study);
                if(fenTest){
                    const auto centre=flight::encounterPoint(team.world.act,0);
                    team.world.act.started|=6;team.world.act.done|=6;
                    for(int j=0;j<2;++j){
                        team.heroes[j].p={centre.x,centre.y+(j?.3f:-.3f)};
                        team.heroes[j].shield=0;
                        team.heroes[j].act.taken|=6;
                        auto& pouch=team.heroes[j].shards;
                        pouch.drop(centre,11+j);
                        pouch.drop({centre.x+8,centre.y},21+j);
                    }
                    team.world.p=team.heroes[0].p;team.world.shield=0;
                }
                if(FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("MarchPeers")))
                    team.world.need=3.f;
                if(udp&&FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&
                   FParse::Param(FCommandLine::Get(),TEXT("MarchGuardian"))){
                    auto& act=team.world.act;
                    act.done=act.started=14;
                    for(int j=0;j<4;++j){
                        team.heroes[j].act.taken=14;
                        team.heroes[j].p={42.75f,j?2.f:-2.f};
                    }
                    team.world.p=team.heroes[0].p;
                }
            }else if(state.mode==1){
                if(FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("VaultTrial")))
                    team.world.wave=2;
                flight::embark(team.world,state.tier);
                if(FParse::Param(FCommandLine::Get(),TEXT("SkyTest"))&&FParse::Param(FCommandLine::Get(),TEXT("FateTrial"))){
                    auto& v=team.world;
                    v.wave=3;v.route.completed=2;v.route.trail[0]=1;v.route.trail[1]=2;
                    flight::takeRoad(v,0);
                    v.vault={};v.route.event=2;
                    team.tick(mask);
                }else team.deal();deadline=FPlatformTime::Seconds()+(team.world.route.choosing?flight::RoadSeconds:flight::PickSeconds);
            }
        }
        ++state.epoch;
        state.roster=roster;state.finished=completed;state.again=0;state.pingTime=0;
        queued=previousFx=0;totalFx=0;acc=0;endTime=0;nextSave=0;retired=false;
        playing=true;nextSend=0;directory.hide();
    }
    void Tune(int seat,uint32 action,double now){
        if(!playing||seat<0||seat>=4||!action||action>12||now-peers[seat].lastTune<.095)return;
        peers[seat].lastTune=now;
        if(flight::adjustTrial(team.world,seat,int(action)))sail::LogTrial(team.world,checkpoint);
    }
    #include "Session.inl"
};
#include "CompanyNet.inl"
