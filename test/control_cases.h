#include "Controls.h"
#include <vector>
#include <cassert>
struct Clock {
    uint32_t now=0xfffffff0u;
    ButtonManager keys;
    std::vector<Gesture> events;
    void run(unsigned ms,bool down=false) {
        while(ms--) keys.poll(now++,down,false,[&](int gpio,Gesture g){
            assert(gpio==14);
            events.push_back(g);
            return false;
        });
    }
};
void testControls() {
    using G=Gesture;
    for(unsigned gap:{499,500,501}) {
        Clock f;
        f.run(80,true); f.run(gap-80); f.run(80,true); f.run(600);
        if(gap<=500) assert(f.events==std::vector<G>{G::Double});
        else assert((f.events==std::vector<G>{G::Single,G::Single}));
    }
    for(unsigned duration:{1999,2000}) {
        Clock f;
        f.run(duration,true); f.run(600);
        assert(f.events==std::vector<G>{duration==2000?G::Long:G::Single});
    }
    Clock f;
    f.run(20,true); f.run(600); assert(f.events.empty());
    f.run(80,true); f.run(100); f.run(2300,true); f.run(600);
    assert(f.events==std::vector<G>{G::Long});
    f.keys.cancel(f.now); f.run(3000,true); f.run(600);
    assert(f.events.size()==1);
    f.run(80,true); f.run(600); assert(f.events.back()==G::Single);
    Controls c;
    PageManager::Item list[51]{};
    for(unsigned i=0;i<51;++i) list[i]={i+1,i!=1};
    assert(!c.pages.reconcile(list,51) && c.pages.reconcile(list,50));
    assert(c.pages.count==49 && !c.pages.select(2));
    c.dispatch(14,G::Single,0); assert(c.pages.current()==50);
    c.dispatch(0,G::Single,1); assert(c.pages.current()==1);
    c.dispatch(0,G::Single,2); assert(c.pages.current()==3);
    c.dispatch(14,G::Single,3); assert(c.pages.current()==1);
    Controls single;
    for(int pin:{14,0}) {
        single.dispatch(pin,G::Single,42);
        assert(single.pages.current()==1);
    }
    assert(c.pages.select(50)); c.pages.next(); assert(c.pages.current()==1);
    assert(!c.slide.configure(true,0,0) && !c.slide.configure(true,3601,0));
    assert(c.slide.configure(true,1,0xffffff00));
    c.tick(743); assert(c.pages.current()==1);
    c.tick(744); assert(c.pages.current()==3);
    c.dispatch(0,G::Single,1000); c.tick(1999); assert(c.pages.current()==4);
    c.dispatch(0,G::Double,1999); assert(c.reverse);
    c.tick(2000); assert(c.pages.current()==5);
    c.dispatch(14,G::Single,2001); assert(c.pages.current()==6 && c.brightness==100);
    c.dispatch(0,G::Single,2002);
    assert(c.pages.current()==5 && c.slide.since==2002);
    puts("TC-003/004/016 previous, next, wrap, rotation PASS");
    for(unsigned level:{30,60,90,30}) {
        c.dispatch(14,G::Long,2002); assert(c.brightness==level && c.pages.current()==5);
    }
    c.dispatch(0,G::Long,2100);
    c.tick(9000); assert(c.help.number==1 && c.pages.current()==5);
    c.dispatch(0,G::Single,9001); c.dispatch(0,G::Long,9002);
    c.dispatch(14,G::Double,9003); c.dispatch(0,G::Double,9004);
    assert(c.help.number==1 && c.reverse && c.slide.enabled);
    for(int i=0;i<5;++i) c.dispatch(14,G::Single,9005);
    assert(c.help.number==5);
    c.dispatch(0,G::Single,9006); assert(c.help.number==4);
    c.dispatch(14,G::Long,10000); c.tick(10999); assert(!c.help.number && c.pages.current()==5);
    c.tick(11000); assert(c.pages.current()==6);
    c.dispatch(0,G::Double,11001); c.tick(60000); assert(c.pages.current()==6);
    c.dispatch(0,G::Long,60001); list[5].enabled=false;
    assert(c.pages.reconcile(list,10)); c.dispatch(14,G::Long,60002);
    assert(c.pages.current()==1);
    Controls restored;
    assert(restored.restore(c.settings()) && restored.reverse && !restored.slide.enabled);
    assert(!restored.restore(99) && restored.reverse);
    ButtonManager both;
    int calls=0;
    for(unsigned i=0;i<3000;++i) both.poll(i,true,true,[&](int pin,G g){
        assert(pin==14 && g==G::Long); ++calls; return true;
    });
    assert(calls==1);
    puts("TC-P30 controls, TC-031/032/055-058/065/068 PASS");
}
