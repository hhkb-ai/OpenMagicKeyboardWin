#include <assert.h>
#include <stdio.h>
#include "ReportTransform.h"

int main(void)
{
    A2450_TRANSFORM_STATE s;
    const UCHAR bits[] = {1,2,0,0,0,0,4,8,16,32,64,128};
    const UCHAR chord[] = {43,22,11,17};
    for (int m=0;m<256;m++) for(int f=0;f<256;f++) {
        UCHAR r[10]={1,(UCHAR)m,0,4,0,0,0,0,0,(UCHAR)f};
        A2450TransformStateInit(&s);
        A2450TransformKeyboardReport(r,10,&s);
        assert(r[1]==((m&254)|((f&2)>>1)) && r[9]==(f&253));
        assert(s.FnLayerActive==(m&1) && r[3]==4);
    }
    for(int l=0;l<2;l++) for(int k=0;k<12;k++) {
        UCHAR r[10]={1,(UCHAR)l,0,(UCHAR)(58+k)}, up[10]={1};
        A2450TransformStateInit(&s);
        for(int pass=0;pass<2;pass++) {
            r[1]=(UCHAR)(l^pass);
            r[3]=(UCHAR)(58+k);
            A2450TransformKeyboardReport(r,10,&s);
            assert(A2450TopRow(r,&s)==(l?0:bits[k]));
            if(l) assert(r[3]==58+k && !r[1]);
            else if(bits[k]) assert(!r[3] && !r[1]);
            else assert(r[1]==8 && r[3]==chord[k-2]);
        }
        A2450TransformKeyboardReport(up,10,&s);
        assert(!A2450TopRow(up,&s) && !s.HeldRow && !s.StandardRow);
    }
    UCHAR bad[11]={1,1}, nav[10]={1,1,0,42,79,80,81,82};
    assert(!A2450TransformKeyboardReport(bad,9,&s));
    assert(!A2450TransformKeyboardReport(bad,11,&s));
    bad[0]=0x90;
    assert(!A2450TransformKeyboardReport(bad,10,&s) && bad[1]==1);
    A2450TransformKeyboardReport(nav,10,&s);
    assert(nav[3]==76 && nav[4]==77 && nav[5]==74 && nav[6]==78 && nav[7]==75);
    puts("PASS: 65536 modifier/Apple combinations, 24 row sequences, invalid reports and navigation");
    return 0;
}
