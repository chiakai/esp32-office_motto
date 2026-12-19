#include "ConfigurationManager.h"
#include <string>
using namespace cfg;
struct FakeDisk:Backend {
    std::string files[2],kv[2][2];
    int fault=0;
    bool jsonWrite(int i,const char* p,size_t n) override {
        files[i].assign(p,fault==1?n/2:n);
        return fault!=1;
    }
    size_t jsonRead(int i,char* p,size_t n) override {
        if(fault==3 || files[i].size()>n) return 0;
        memcpy(p,files[i].data(),files[i].size());
        return files[i].size();
    }
    bool put(int i,bool marker,const void* p,size_t n) override {
        if(fault==(marker?5:2)) return false;
        kv[i][marker].assign((const char*)p,n);
        return true;
    }
    bool get(int i,bool marker,void* p,size_t n) override {
        if(fault==4 || kv[i][marker].size()!=n) return false;
        memcpy(p,kv[i][marker].data(),n);
        return true;
    }
};
void testConfig(TextLayoutEngine& engine) {
    FakeDisk disk;
    ConfigurationManager m(disk,engine);
    std::ifstream file("test/single_page.json",std::ios::binary);
    std::string data((std::istreambuf_iterator<char>(file)),{});
    Secrets initial{};
    // New installations have no AP password.
    assert(!m.recover());
    assert(m.defaults(data.data(),data.size(),initial,"OfficeMotto-1234",60)==Result::Ok);
    char buf[16384];
    assert(m.exportJson(buf,sizeof buf));
    std::string original(buf);
    assert(!m.exportJson(buf,4));
    std::vector<uint16_t> preview(app::framePixels);
    auto priorA=disk.files[0],priorB=disk.files[1];
    assert(m.preview(original.data(),original.size(),preview.data())==Result::Ok);
    assert(std::find_if(preview.begin(),preview.end(),[](uint16_t v){return v!=0xffff;})!=preview.end());
    assert(m.preview("{}",2,preview.data())!=Result::Ok);
    assert(m.exportJson(buf,sizeof buf) && original==buf && disk.files[0]==priorA && disk.files[1]==priorB);
    puts("TC-062 preview isolated PASS");
    auto change=[&](std::string from,std::string to){
        auto v=original;
        v.replace(v.find(from),from.size(),to);
        return v;
    };
    for(auto bad:{original+"x",change("schemaVersion","unknown"),change("schemaVersion\":1","schemaVersion\":2"),
        change("true","1"),change("true","false"),change("60","99"),change("#063F98","#000000"),
        change("意見接受","   "),change("意見接受","\xff"),change("意見接受",std::string(257,'A')),
        change("意見接受","😀"),change("意見接受","A\\u0000B"),change("\"id\":1","\"id\":1,\"id\":2"),
        change("lineCount\":3","lineCount\":1"),change("intervalSeconds\":5","intervalSeconds\":3601")}) {
        assert(m.importJson(bad.data(),bad.size())!=Result::Ok);
    }
    auto pos=original.find("[{");
    auto item=original.substr(pos+1,original.size()-pos-3);
    auto many=original.substr(0,pos+1)+item;
    auto duplicate=many+","+item+"]}";
    assert(m.importJson(duplicate.data(),duplicate.size())==Result::Invalid);
    for(int id=2;id<=51;id++) {
        auto copy=item;
        copy.replace(copy.find("\"id\":1"),6,"\"id\":"+std::to_string(id));
        many+=","+copy;
        if(id==50) {
            auto full=many+"]}";
            FakeDisk disk50;
            ConfigurationManager fifty(disk50,engine);
            assert(fifty.defaults(data.data(),data.size(),initial,"OfficeMotto-1234",60)==Result::Ok);
            assert(fifty.importJson(full.data(),full.size())==Result::Ok);
            ConfigurationManager recovered(disk50,engine);
            assert(recovered.recover() && recovered.page(50).count==3);
            // Distinct text exercises the document pool even with string deduplication.
            size_t offset=0;
            for(int k=0;k<150;k++) {
                offset=full.find("\"text\":\"",offset)+8;
                auto stop=full.find('"',offset);
                auto idText=std::to_string(k);
                auto text=idText+std::string(224-idText.size(),'i')+std::string(64,'\\');
                full.replace(offset,stop-offset,text);
                offset+=text.size();
            }
            assert(full.size()>48000 && full.size()<limit);
            assert(fifty.importJson(full.data(),full.size())==Result::Ok);
            assert(recovered.recover() && strlen(recovered.page(50).lines[2].text)==256);
            printf("TC-P57 pages=50 bytes=%zu PASS\n",full.size());
        }
    }
    many+="]}";
    assert(m.importJson(many.data(),many.size())==Result::Invalid);
    {
        FakeDisk other;
        ConfigurationManager ordered(other,engine);
        assert(ordered.defaults(data.data(),data.size(),initial,"OfficeMotto-1234",100)==Result::Ok);
        auto second=item;
        second.replace(second.find("\"id\":1"),6,"\"id\":4294967295");
        auto first=item;
        first.replace(first.find("true"),4,"false");
        auto large=original.substr(0,pos+1)+first+","+second+"]}";
        large.resize(limit,' ');
        assert(ordered.importJson(large.data(),large.size())==Result::Ok);
        Controls applied;
        ordered.apply(applied,0);
        assert(applied.pages.count==1 && applied.pages.current()==UINT32_MAX);
        assert(ordered.page(UINT32_MAX).count==3 && ordered.page(1).count==0);
        auto sta=change("\"mode\":\"AP\"","\"mode\":\"STA\"");
        sta.replace(sta.find("\"ssid\":\"\""),9,"\"ssid\":\"test\"");
        assert(ordered.importJson(sta.data(),sta.size())==Result::Password);
    }
    assert(m.importJson("x",65537)==Result::Size);
    auto updated=change("OfficeMotto-1234\"","OfficeMotto-1234\",\"password\":\"test-only-B\"");
    assert(m.importJson(updated.data(),updated.size())==Result::Password);
    assert(m.importJson(updated.data(),updated.size(),true)==Result::Password);
    updated=change(R"("sta":{"ssid":"")",R"("sta":{"ssid":"","password":"test-only-B")");
    for(int fault=1;fault<=5;fault++) {
        disk.fault=fault;
        assert(m.importJson(updated.data(),updated.size(),true)==Result::Storage);
        disk.fault=0;
        ConfigurationManager reboot(disk,engine);
        assert(reboot.recover() && reboot.exportJson(buf,sizeof buf) && original==buf);
        assert(m.exportJson(buf,sizeof buf) && original==buf);
    }
    assert(m.importJson(updated.data(),updated.size(),true)==Result::Ok);
    assert(m.exportJson(buf,sizeof buf) && !strstr(buf,"password") && !strstr(buf,"test-only"));
    assert(m.importJson(original.data(),original.size())==Result::Ok);
    assert(disk.kv[0][0].find("test-only-B")!=std::string::npos);
    assert(m.saveButtons(30|256|512)==Result::Ok);
    Controls c;
    ConfigurationManager reboot(disk,engine);
    assert(reboot.recover());
    reboot.apply(c,0);
    assert(c.settings()==(30|256|512) && reboot.page(1).count==3);
    for(int kind=0;kind<3;kind++) {
        FakeDisk broken=disk;
        (kind==0?broken.files[1]:broken.kv[1][kind-1])[0]^=1;
        ConfigurationManager fallback(broken,engine);
        assert(fallback.recover() && fallback.exportJson(buf,sizeof buf) && original==buf);
    }
    puts("TC-P40 validation, redaction, rollback, reboot PASS");
}
