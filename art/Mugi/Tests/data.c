// Plain C consumer. No Apple SDK needed.
#include "../../../demo/app/MugiVector/MugiVectorData.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
int main(void) {
    const MGVClip order[]={MGVLounge,MGVRun,MGVSit,MGVSnack,MGVDrowsy,MGVSleep};
    assert(COUNT(order)==MGVComicPanelCount);
    unsigned cursor=0;
    for (size_t i=0;i<COUNT(order);i++){
        const MGVComicPanel p=MGVComicPanels[i];
        assert(p.clip==order[i] && p.firstFrame==cursor);
        assert(p.frameCount==MGVClips[p.clip].frames*(p.clip==MGVRun?4:1));
        cursor+=p.frameCount;
    }
    assert(cursor==MGVComicFrames);
    assert(MGVLounge==0 && MGVSit==8 && MGVStand==17 && MGVNotes==28 && MGVRun==29);
    const char *names[]={"shadow","tail","body","pawNear","pawFar","cream",
        "earNear","earFar","head","cheeks","eyes","nose","mouth"};
    const MGVDescriptor portrait=MGVClips[MGVPortrait];
    assert(portrait.nodeCount==1+2*COUNT(names));
    for(size_t i=0;i<COUNT(names);i++){
        const MGVNode *part=MGVNodes+portrait.firstNode+1+2*i;
        assert(part->parent==0 && part->name && !strcmp(names[i],part->name));
        assert(part[1].content>=0 && (size_t)part[1].parent==1+2*i);
    }
    for (size_t i=0;i<COUNT(MGVBrushes);i++){
        MGVBrush b=MGVBrushes[i];
        size_t j=b.first,end=j+b.count;
        assert(end<=COUNT(MGVPaths) && MGVPaths[j]==MGVMove);
        while(j<end){
            int op=(int)MGVPaths[j++];
            assert(op>=MGVMove && op<=MGVClose);
            j+=op==MGVClose?0:op==MGVCubic?6:2;
            assert(j<=end);
        }
    }
    for (unsigned m=0;m<MGVClipCount;m++) {
        const MGVDescriptor d=MGVClips[m];
        assert(d.nodeCount<=MGVMaxNodes && d.nodeCount>0 && d.frames>0);
        assert(d.firstNode+d.nodeCount<=COUNT(MGVNodes));
        assert(d.name && d.still>=0 && d.still<=1);
        for(unsigned j=0;j<m;j++)assert(strcmp(MGVClips[j].name,d.name));
        for(int i=0;i<d.nodeCount;i++){
            const MGVNode n=MGVNodes[d.firstNode+i];
            assert((i==0 && n.parent==-1)||(i>0 && n.parent>=0 && n.parent<i));
            if(i)assert(MGVNodes[d.firstNode+n.parent].content<0);
            if(n.content>=0){
                assert((size_t)n.content<COUNT(MGVBrushes));continue;
            }
            size_t channel=d.firstTrack-1-n.content;
            assert(channel<COUNT(MGVTracks));
            const MGVTrack t=MGVTracks[channel];
            if(!t.count)continue;
            assert((size_t)t.first+t.count<=COUNT(MGVKeys));
            const MGVKey *v=MGVKeys+t.first;
            assert(v[0].frame==0);
            if(t.count>1)assert(v[t.count-1].frame==d.frames);
            for(int k=0;k<t.count;k++){
                assert(isfinite(v[k].x+v[k].y+v[k].degrees+v[k].sx+v[k].sy+v[k].opacity));
                assert(v[k].opacity>=0&&v[k].opacity<=1);
                if(k)assert(v[k].frame>v[k-1].frame);
            }
            MGVKey a=v[0],b=v[t.count-1];
            assert(a.x==b.x&&a.y==b.y&&a.degrees==b.degrees&&a.sx==b.sx&&a.sy==b.sy&&a.opacity==b.opacity);
        }
    }
    for(unsigned i=0;i<MGVSlotCount;i++){
        assert((unsigned)MGVSlots[i].clip<MGVClipCount);
        assert(MGVSlots[i].phase>=0&&MGVSlots[i].phase<=1);
    }
    printf("%d clips, %d slots, %zu brushes, %zu keyframes OK\n", MGVClipCount, MGVSlotCount, COUNT(MGVBrushes), COUNT(MGVKeys));
}
