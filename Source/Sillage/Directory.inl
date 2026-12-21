// EOS is the discovery index. Admission, capacity and reconnects are
// checked on every connection by the host, even for cached search results.
struct FDirectory {
    EOS_HLobby api=nullptr;
    EOS_ProductUserId user=nullptr;
    EOS_HLobbySearch search=nullptr;
    FString id,name,issue;
    FString bucket=TEXT("Sillage_20260_Win64");
    FGuid ticket;
    bool campaign=false,wanted=false,busy=false,query=false,listed=false,probe=false;
    // A successful publish is not proof that the search index contains this ticket yet.
    bool verified=false,alternate=false,secondary=false,queuedRefresh=false,watching=false;
    bool qaMirror=false,qaMiss=false;
    int searches=0,raw=0,skipped=0,other=0,full=0,own=0;
    double pollAt=0,verifyAt=0,listedAt=0;
    int published=-1;
    double refreshAt=0,started=0;
    TArray<sail::Cabin::Row> results;
    void release(){
        if(search){EOS_LobbySearch_Release(search);search=nullptr;}
    }
    static FString ownerText(EOS_ProductUserId owner){
        char text[EOS_PRODUCTUSERID_MAX_LENGTH+1]{};int32 len=sizeof(text);
        if(!owner||EOS_ProductUserId_ToString(owner,text,&len)!=EOS_EResult::EOS_Success)return {};
        return ANSI_TO_TCHAR(text);
    }
    void hide(){
        wanted=listed=verified=false;verifyAt=listedAt=0;
        ticket.Invalidate();
    }
    void error(EOS_EResult result){
        hide();busy=false;
        issue=ANSI_TO_TCHAR(EOS_EResult_ToString(result));
        refreshAt=FPlatformTime::Seconds()+3;
    }
    void remove(){
        if(id.IsEmpty()||busy)return;
        busy=true;
        FTCHARToUTF8 key(*id);
        EOS_Lobby_DestroyLobbyOptions opts{EOS_LOBBY_DESTROYLOBBY_API_LATEST,user,key.Get()};
        EOS_Lobby_DestroyLobby(api,&opts,this,[](const EOS_Lobby_DestroyLobbyCallbackInfo* d){
            auto& f=*static_cast<FDirectory*>(d->ClientData);
            f.busy=false;
            if(d->ResultCode!=EOS_EResult::EOS_Success&&d->ResultCode!=EOS_EResult::EOS_NotFound){
                f.error(d->ResultCode);return;
            }
            f.id.Reset();f.published=-1;f.listed=false;
        });
    }
    void create(){
        busy=true;issue.Reset();
        FTCHARToUTF8 group(*bucket);
        EOS_Lobby_CreateLobbyOptions opts{};
        opts.ApiVersion=EOS_LOBBY_CREATELOBBY_API_LATEST;
        opts.LocalUserId=user;opts.MaxLobbyMembers=4;
        opts.PermissionLevel=EOS_ELobbyPermissionLevel::EOS_LPL_PUBLICADVERTISED;
        opts.BucketId=group.Get();opts.bDisableHostMigration=EOS_TRUE;
        EOS_Lobby_CreateLobby(api,&opts,this,[](const EOS_Lobby_CreateLobbyCallbackInfo* d){
            auto& f=*static_cast<FDirectory*>(d->ClientData);
            f.busy=false;
            if(d->ResultCode!=EOS_EResult::EOS_Success){f.error(d->ResultCode);return;}
            f.id=ANSI_TO_TCHAR(d->LobbyId);
            f.published=-1;
        });
    }
    static EOS_Lobby_AttributeData attribute(const char* key,const char* value){
        EOS_Lobby_AttributeData a{};
        a.ApiVersion=EOS_LOBBY_ATTRIBUTEDATA_API_LATEST;a.Key=key;
        a.ValueType=EOS_EAttributeType::EOS_AT_STRING;a.Value.AsUtf8=value;
        return a;
    }
    void publish(int seats){
        FTCHARToUTF8 key(*id);
        EOS_Lobby_UpdateLobbyModificationOptions opts{EOS_LOBBY_UPDATELOBBYMODIFICATION_API_LATEST,user,key.Get()};
        EOS_HLobbyModification mod=nullptr;
        auto result=EOS_Lobby_UpdateLobbyModification(api,&opts,&mod);
        if(result!=EOS_EResult::EOS_Success){error(result);return;}
        // A public ticket is revocable. Never send the private invitation to the index.
        if(!ticket.IsValid())ticket=FGuid::NewGuid();
        FString row=FString::Printf(TEXT("%s|%d|%s"),*name,seats,*ticket.ToString());
        FTCHARToUTF8 value(*row);
        auto data=attribute("SILLAGE_ROOM",value.Get());
        EOS_LobbyModification_AddAttributeOptions add{EOS_LOBBYMODIFICATION_ADDATTRIBUTE_API_LATEST,&data,EOS_ELobbyAttributeVisibility::EOS_LAT_PUBLIC};
        result=EOS_LobbyModification_AddAttribute(mod,&add);
        // Keep the 1.6.0 invitation format. Older rooms have no mode attribute.
        if(result==EOS_EResult::EOS_Success){
            auto mode=attribute("SILLAGE_MODE",campaign?"campaign":"survival");
            add.Attribute=&mode;
            result=EOS_LobbyModification_AddAttribute(mod,&add);
        }
        // Older clients search the same protocol bucket. A second, explicit public
        // attribute allows a fresh parameter search if that index returns no rooms.
        if(result==EOS_EResult::EOS_Success){
            FTCHARToUTF8 indexValue(*bucket);
            auto tag=attribute("SILLAGE_INDEX",indexValue.Get());
            add.Attribute=&tag;
            result=EOS_LobbyModification_AddAttribute(mod,&add);
        }
        if(result==EOS_EResult::EOS_Success){
            busy=true;published=seats;
            EOS_Lobby_UpdateLobbyOptions update{EOS_LOBBY_UPDATELOBBY_API_LATEST,mod};
            EOS_Lobby_UpdateLobby(api,&update,this,[](const EOS_Lobby_UpdateLobbyCallbackInfo* d){
                auto& f=*static_cast<FDirectory*>(d->ClientData);
                f.busy=false;
                if(d->ResultCode!=EOS_EResult::EOS_Success)f.error(d->ResultCode);
                else{
                    f.listed=f.wanted&&f.ticket.IsValid();
                    f.verified=false;
                    f.listedAt=FPlatformTime::Seconds();
                    f.verifyAt=f.listedAt+3.2;
                }
            });
        }else error(result);
        EOS_LobbyModification_Release(mod);
    }
    void sync(int mask){
        if(!api||!user||busy||FPlatformTime::Seconds()<refreshAt)return;
        if(!wanted){remove();return;}
        int seats=0;
        for(int i=0;i<4;++i)seats+=(mask>>i)&1;
        if(id.IsEmpty())create();
        else if(published!=seats||!ticket.IsValid())publish(seats);
    }
    void resultAt(uint32 index,TArray<sail::Cabin::Row>& found){
        EOS_LobbySearch_CopySearchResultByIndexOptions opts{EOS_LOBBYSEARCH_COPYSEARCHRESULTBYINDEX_API_LATEST,index};
        EOS_HLobbyDetails detail=nullptr;
        if(EOS_LobbySearch_CopySearchResultByIndex(search,&opts,&detail)!=EOS_EResult::EOS_Success){++skipped;return;}
        EOS_LobbyDetails_GetLobbyOwnerOptions ownerOptions{EOS_LOBBYDETAILS_GETLOBBYOWNER_API_LATEST};
        auto owner=EOS_LobbyDetails_GetLobbyOwner(detail,&ownerOptions);
        EOS_LobbyDetails_Info* info=nullptr;
        EOS_LobbyDetails_CopyInfoOptions copy{EOS_LOBBYDETAILS_COPYINFO_API_LATEST};
        if(EOS_LobbyDetails_CopyInfo(detail,&copy,&info)==EOS_EResult::EOS_Success&&info){
            if(!owner)owner=info->LobbyOwnerUserId;
            const bool incompatible=info->BucketId&&*info->BucketId&&bucket!=UTF8_TO_TCHAR(info->BucketId);
            EOS_LobbyDetails_Info_Release(info);
            if(incompatible){++other;EOS_LobbyDetails_Release(detail);return;}
        }
        if(!owner||!EOS_ProductUserId_IsValid(owner)){++skipped;EOS_LobbyDetails_Release(detail);return;}
        if(owner==user&&!probe&&!qaMirror&&!watching){++this->own;EOS_LobbyDetails_Release(detail);return;}
        const int before=found.Num();
        EOS_LobbyDetails_CopyAttributeByKeyOptions get{EOS_LOBBYDETAILS_COPYATTRIBUTEBYKEY_API_LATEST,"SILLAGE_ROOM"};
        EOS_Lobby_Attribute* attr=nullptr;
        if(EOS_LobbyDetails_CopyAttributeByKey(detail,&get,&attr)==EOS_EResult::EOS_Success){
            if(attr->Data&&attr->Data->ValueType==EOS_EAttributeType::EOS_AT_STRING&&attr->Data->Value.AsUtf8){
                const FString desc=UTF8_TO_TCHAR(attr->Data->Value.AsUtf8);
                TArray<FString> fields;
                desc.ParseIntoArray(fields,TEXT("|"),false);
                FGuid route;
                if(fields.Num()==3&&fields[0].Len()<=14&&fields[1].Len()==1&&fields[2].Len()==32&&
                   FGuid::ParseExact(fields[2],EGuidFormats::Digits,route)&&route.IsValid()){
                    char nick[16]{};
                    FCStringAnsi::Strncpy(nick,TCHAR_TO_ANSI(*fields[0]),16);
                    int seats=FCString::Atoi(*fields[1]);
                    FString address=ownerText(owner);
                    if(seats==4){++full;EOS_Lobby_Attribute_Release(attr);EOS_LobbyDetails_Release(detail);return;}
                    if(validName(nick)&&seats>0&&seats<4&&!address.IsEmpty()){
                        int mode=-1;
                        EOS_Lobby_Attribute* tag=nullptr;
                        EOS_LobbyDetails_CopyAttributeByKeyOptions queryMode{EOS_LOBBYDETAILS_COPYATTRIBUTEBYKEY_API_LATEST,"SILLAGE_MODE"};
                        if(EOS_LobbyDetails_CopyAttributeByKey(detail,&queryMode,&tag)==EOS_EResult::EOS_Success){
                            if(tag->Data&&tag->Data->ValueType==EOS_EAttributeType::EOS_AT_STRING&&tag->Data->Value.AsUtf8){
                                const FString value=UTF8_TO_TCHAR(tag->Data->Value.AsUtf8);
                                if(value==TEXT("campaign"))mode=1;
                                if(value==TEXT("survival"))mode=0;
                            }
                            EOS_Lobby_Attribute_Release(tag);
                        }
                        found.Add(sail::Cabin::Row{fields[0],address+TEXT("/")+route.ToString(),seats,mode});
                    }
                }
            }
            EOS_Lobby_Attribute_Release(attr);
        }
        if(found.Num()==before)++skipped;
        EOS_LobbyDetails_Release(detail);
    }
    bool pending()const{return query||secondary;}
    void done(EOS_EResult result){
        query=false;
        const double now=FPlatformTime::Seconds();
        pollAt=now+6;
        if(result!=EOS_EResult::EOS_Success&&result!=EOS_EResult::EOS_NotFound){
            if(!watching)issue=ANSI_TO_TCHAR(EOS_EResult_ToString(result));
            verifyAt=pollAt=now+12;
            return;
        }
        TArray<sail::Cabin::Row> found;
        if(result==EOS_EResult::EOS_Success){
            EOS_LobbySearch_GetSearchResultCountOptions opt{EOS_LOBBYSEARCH_GETSEARCHRESULTCOUNT_API_LATEST};
            const uint32 count=EOS_LobbySearch_GetSearchResultCount(search,&opt);
            raw+=int(count);
            for(uint32 i=0;i<count;++i)resultAt(i,found);
        }
        if(watching){
            // Only an exact read-back of the current ticket counts. A late result
            // cannot re-open a room that went private or started in the meantime.
            verified=listed&&wanted&&ticket.IsValid()&&found.ContainsByPredicate([&](const sail::Cabin::Row& row){
                return row.route==ownerText(user)+TEXT("/")+ticket.ToString()&&row.seats==published;
            });
            verifyAt=now+(verified?30:6);
        }
        if(!alternate&&(watching?!verified:found.IsEmpty())){
            secondary=true;pollAt=now+.65;
            return;
        }
        if(!watching){
            found.Sort([](const sail::Cabin::Row& a,const sail::Cabin::Row& b){
                const int order=a.host.Compare(b.host);
                return order==0?a.route<b.route:order<0;
            });
            results=MoveTemp(found);
            issue.Reset();
            ++searches;
            if(results.IsEmpty())pollAt=now+4;
        }
    }
    void find(bool fallback=false,bool verify=false){
        if(!api||!user||query)return;
        release();secondary=false;alternate=fallback;watching=verify;
        if(!fallback){raw=skipped=other=full=own=0;started=FPlatformTime::Seconds();}
        EOS_Lobby_CreateLobbySearchOptions opts{EOS_LOBBY_CREATELOBBYSEARCH_API_LATEST,100};
        auto result=EOS_Lobby_CreateLobbySearch(api,&opts,&search);
        if(result!=EOS_EResult::EOS_Success){done(result);return;}
        const FString queryBucket=qaMirror&&qaMiss&&!fallback?bucket+TEXT("_empty"):bucket;
        if(!fallback)qaMiss=false;
        FTCHARToUTF8 group(*queryBucket);
        auto data=attribute(fallback?"SILLAGE_INDEX":EOS_LOBBY_SEARCH_BUCKET_ID,group.Get());
        EOS_LobbySearch_SetParameterOptions filter{EOS_LOBBYSEARCH_SETPARAMETER_API_LATEST,&data,EOS_EComparisonOp::EOS_CO_EQUAL};
        result=EOS_LobbySearch_SetParameter(search,&filter);
        if(result!=EOS_EResult::EOS_Success){done(result);return;}
        EOS_LobbySearch_FindOptions findOpts{EOS_LOBBYSEARCH_FIND_API_LATEST,user};
        query=true;
        EOS_LobbySearch_Find(search,&findOpts,this,[](const EOS_LobbySearch_FindCallbackInfo* d){
            static_cast<FDirectory*>(d->ClientData)->done(d->ResultCode);
        });
    }
    void poll(double now,bool browser){
        if(query||!api||!user)return;
        if(!browser&&!probe&&(!listed||!wanted||busy||published>=4)){secondary=false;return;}
        if(secondary){
            if(now>=pollAt)find(true,watching);
        }else if(browser){
            if(now>=pollAt||(queuedRefresh&&now-started>=1)){
                queuedRefresh=false;find();
            }
        }else if(!probe&&now>=verifyAt)find(false,true);
    }
};
