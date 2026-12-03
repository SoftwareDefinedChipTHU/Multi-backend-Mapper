def i32 @fft with params: ptr %0, ptr %1, ptr %2, ptr %3, i32 %4, params end
entry:
    %4=loadi i32  5
    %3=loadi ptr  4
    %2=loadi ptr  3
    %1=loadi ptr  2
    %0=loadi ptr  1
    %6=bshr i32  %4 1
    %7=uneq i32  %6 0
    %8=loopout i32 pred %7 0
    %9=loopout i32 pred %7 %6
    %10=loopout i32 pred %7 %4
    %11=loopout ptr pred %7 %0
    %12=loopout ptr pred %7 %1
    %13=loopout ptr pred %7 %2
    %14=loopout ptr pred %7 %3
    %15=gen i32 pred 1 1
    %17=bor i32 pred %7 %15 0
    %18=gen i32 pred 1 1
    %20=bor i32 pred %7 %18 0
    %21=gen i32 pred 1 1
    %23=bor i32 pred %7 %21 0
    %24=gen i32 pred 1 1
    %26=bor i32 pred %7 %24 0
    %27=gen i32 pred 1 1
    %29=bor i32 pred %7 %27 0
    %30=gen i32 pred 1 1
    %32=bor i32 pred %7 %30 0
    %brsyi0=br i1 %7 label %.preheader.lr.ph label %Flow1

Flow1:
    %brsyi2=br label %177

.preheader.lr.ph:
    %brsyi1=br label %.preheader

177:

.preheader:
    %.04=philoopdata i32 pred %170 %8 %77
    %39=philoopdata i32 pred %170 %10 %39
    %40=philoopdata ptr pred %170 %11 %40
    %41=philoopdata ptr pred %170 %12 %41
    %42=philoopdata ptr pred %170 %13 %42
    %43=philoopdata ptr pred %170 %14 %43
    %.013=philoopdata i32 pred %170 %9 %169
    %44=philoopcontrol i32 pred %170 %32 %78
    %45=philoopcontrol i32 pred %170 %29 %79
    %46=philoopcontrol i32 pred %170 %26 %80
    %47=philoopcontrol i32 pred %170 %23 %81
    %48=philoopcontrol i32 pred %170 %20 %82
    %49=philoopcontrol i32 pred %170 %17 %83
    %50=slt i32  %.013 %39
    %51=loopout i32 pred %50 %.04
    %52=loopout i32 pred %50 %.013
    %53=loopout ptr pred %50 %40
    %54=loopout ptr pred %50 %41
    %55=loopout i32 pred %50 %39
    %56=loopout ptr pred %50 %42
    %57=loopout ptr pred %50 %43
    %58=loopout reverse i32 pred %50 %.04
    %59=gen i32 pred %49 1
    %60=bor reverse i32 pred %50 %59 0
    %61=bor i32 pred %50 %59 0
    %62=gen i32 pred %48 1
    %63=bor reverse i32 pred %50 %62 0
    %64=bor i32 pred %50 %62 0
    %65=gen i32 pred %47 1
    %66=bor reverse i32 pred %50 %65 0
    %67=bor i32 pred %50 %65 0
    %68=gen i32 pred %46 1
    %69=bor reverse i32 pred %50 %68 0
    %70=bor i32 pred %50 %68 0
    %71=gen i32 pred %45 1
    %72=bor reverse i32 pred %50 %71 0
    %73=bor i32 pred %50 %71 0
    %74=gen i32 pred %44 1
    %75=bor reverse i32 pred %50 %74 0
    %76=bor i32 pred %50 %74 0
    %brsyi3=br i1 %50 label %.lr.ph label %Flow

Flow:
    %77=phibranchdata i32 pred %50 %161 %58
    %78=phibranchcontrol f64 pred %50 %167 %75
    %79=phibranchcontrol f64 pred %50 %166 %72
    %80=phibranchcontrol i32 pred %50 %165 %69
    %81=phibranchcontrol i32 pred %50 %164 %66
    %82=phibranchcontrol i32 pred %50 %163 %63
    %83=phibranchcontrol i32 pred %50 %162 %60
    %brsyi5=br label %168

.lr.ph:
    %brsyi4=br label %84

168:
    %169=bshr i32  %.013 1
    %170=uneq i32  %169 0
    %brsyi10=br i1 %170 label %.preheader label %._crit_edge5

84:
    %.12=philoopdata i32 pred %160 %51 %158
    %85=philoopdata i32 pred %160 %52 %85
    %86=philoopdata ptr pred %160 %53 %86
    %87=philoopdata ptr pred %160 %54 %87
    %88=philoopdata i32 pred %160 %55 %88
    %89=philoopdata ptr pred %160 %56 %89
    %90=philoopdata ptr pred %160 %57 %90
    %.021=philoopdata i32 pred %160 %52 %159
    %91=philoopcontrol i32 pred %160 %76 %154
    %92=philoopcontrol i32 pred %160 %73 %155
    %93=philoopcontrol i32 pred %160 %70 %156
    %94=philoopcontrol i32 pred %160 %67 %116
    %95=philoopcontrol i32 pred %160 %64 %157
    %96=philoopcontrol i32 pred %160 %61 %108
    %97=bor i32  %.021 %85
    %98=bxor i32  %97 %85
    %100=add ptr  %98 %86
    %101=loadi f64 pred %96 %100
    %103=add ptr  %97 %86
    %104=loadi f64 pred %95 %103
    %105=fadd f64  %101 %104
    %106=fsub f64  %101 %104
    %107=storei f64 pred %104 %106 %103
    %108=storei f64 pred %101 %105 %100
    %109=add ptr  %98 %87
    %110=loadi f64 pred %94 %109
    %111=add ptr  %97 %87
    %112=loadi f64 pred %93 %111
    %113=fadd f64  %110 %112
    %114=fsub f64  %110 %112
    %115=storei f64 pred %112 %114 %111
    %116=storei f64 pred %110 %113 %109
    %117=bshl i32  %98 %.12
    %118=sub i32  %88 1
    %119=band i32  %117 %118
    %120=uneq i32  %119 0
    %121=loopout i32 pred %120 %119
    %122=loopout ptr pred %120 %89
    %123=loopout ptr pred %120 %103
    %124=loopout ptr pred %120 %90
    %125=loopout f64 pred %120 %114
    %126=loopout ptr pred %120 %111
    %127=gen i32 pred %107 1
    %128=bor i32 pred %120 %127 0
    %129=bor reverse i32 pred %120 %127 0
    %130=gen i32 pred %115 1
    %131=bor i32 pred %120 %130 0
    %132=bor reverse i32 pred %120 %130 0
    %133=gen i32 pred %92 1
    %134=bor reverse i32 pred %120 %133 0
    %135=bor i32 pred %120 %133 0
    %136=gen i32 pred %91 1
    %137=bor reverse i32 pred %120 %136 0
    %138=bor i32 pred %120 %136 0
    %brsyi6=br i1 %120 label %139 label %153

._crit_edge5:
    %brsyi11=br label %Flow1

153:
    %154=phibranchcontrol f64 pred %120 %145 %137
    %155=phibranchcontrol f64 pred %120 %142 %134
    %156=phibranchcontrol i32 pred %120 %151 %132
    %157=phibranchcontrol i32 pred %120 %152 %129
    %158=add i32  %.12 1
    %159=add i32  %97 1
    %160=slt i32  %159 %88
    %161=loopout reverse i32 pred %160 %158
    %162=loopout reverse i32 pred %160 %108
    %163=loopout reverse i32 pred %160 %157
    %164=loopout reverse i32 pred %160 %116
    %165=loopout reverse i32 pred %160 %156
    %166=loopout reverse f64 pred %160 %155
    %167=loopout reverse f64 pred %160 %154
    %brsyi8=br i1 %160 label %84 label %._crit_edge

139:
    %141=add ptr  %121 %122
    %142=loadi f64 pred %135 %141
    %143=loadi f64 pred %128 %123
    %144=add ptr  %121 %124
    %145=loadi f64 pred %138 %144
    %146=fmul f64  %145 %125
    %147=fsub f64  0 %146
    %t129=fmul f64  %142 %143
    %148=fadd f64  %t129 %147
    %149=fmul f64  %145 %143
    %t151=fmul f64  %142 %125
    %150=fadd f64  %t151 %149
    %151=storei f64 pred %131 %150 %126
    %152=storei f64 pred %143 %148 %123
    %brsyi7=br label %153

._crit_edge:
    %brsyi9=br label %Flow

@fft end
