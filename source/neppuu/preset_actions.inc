static void startPreset(int op){
    if(op==TPAGE){
        if(!loadBook()){msg("テンプレートの読込に失敗");return;}
        push(PRESETS);if(!book.count)V.btn=0;
        return;
    }
    if(op==TREVIEW){
        memcpy(&draft,&book.rows[V.sel],sizeof draft);
        useBalance=balance;
        push(REVIEW);V.btn=0;return;
    }
    editing=op==TEDIT?V.sel:(int)book.count;
    if(editing>=32){msg("テンプレートは32件までです");return;}
    memset(&draft,0,sizeof draft);
    if(op==TEDIT)memcpy(&draft,&book.rows[editing],sizeof draft);
    if(op==TCURRENT)for(int i=0;i<8;i++)draft.v[i]=points(row[selected],i);
    editBalance=B_OFF;
    push(DESIGN);
}
static void presetAction(int op){
    switch(op){
    case TPAGE:case TREVIEW:case TCURRENT:case TNEW:case TEDIT:startPreset(op);break;
    case TBAL:if(V.page==REVIEW)useBalance=!useBalance;else editBalance=(editBalance+1)%B_COUNT;break;
    case TSIGN:
        if(!draft.v[V.sel])V.negativeZero^=1u<<V.sel;
        else draftValue(V.sel,-draft.v[V.sel]);
        break;
    case TDELETE:prompt(TREMOVE,0,"テンプレートを削除しますか？",book.rows[V.sel].name);break;
    case TREMOVE:
        memcpy(&stageBook,&book,sizeof book);
        stageBook.count--;
        for(int i=V.sel;i<(int)stageBook.count;i++)memcpy(stageBook.rows+i,stageBook.rows+i+1,sizeof(Pattern));
        memset(stageBook.rows+stageBook.count,0,sizeof(Pattern));
        if(storeBook())V.btn=book.count?-1:0;
        break;
    case TSAVE:
        if(!keyboard(gameText("テンプレート名"),draft.name,sizeof draft.name,false,15))break;
        if(!draft.name[0]){msg("名前を入力してください");break;}
        for(int i=0;i<(int)book.count;i++)if(i!=editing&&!strcmp(draft.name,book.rows[i].name)){
            msg("同じ名前があります");return;
        }
        prompt(TUPDATE,0,"テンプレートを保存しますか？",draft.name);
        break;
    case TUPDATE:
        memcpy(&stageBook,&book,sizeof book);
        memcpy(stageBook.rows+editing,&draft,sizeof draft);
        if(editing==(int)book.count)stageBook.count++;
        if(storeBook()){pop();V.sel=editing;V.btn=-1;}
        break;
    case TAPPLY:
        if(useBalance&&projectPattern()>999){msg("自由値999を超えています");break;}
        prompt(TCOMMIT,0,"振り分けを置き換えますか？",draft.name);break;
    case TCOMMIT:{
        int p=row[selected],used=projectPattern();
        if(useBalance&&used>999){msg("自由値999を超えています");break;}
        for(int i=0;i<8;i++)set16(p+44+i*2,previewPattern.v[i]);
        pop();pop();V.negativeZero=0;V.btn=-1;break;
    }
    case TDROP:pop();break;
    }
}
