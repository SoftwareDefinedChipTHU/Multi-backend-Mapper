def i32 @mergesort with params: ptr %0, ptr %1, i32 %2, params end
entry:
    %2=loadi i32  3
    %1=loadi ptr  2
    %0=loadi ptr  1
    %4=slt i32  1 %2
    %5=loopout i32 pred %4 1
    %6=loopout i32 pred %4 %2
    %7=loopout ptr pred %4 %0
    %8=loopout ptr pred %4 %1
    %9=gen i32 pred 1 1
    %11=bor i32 pred %4 %9 0
    %12=gen i32 pred 1 1
    %14=bor i32 pred %4 %12 0
    %brsyi0=br i1 %4 label %.preheader1.lr.ph label %Flow6

Flow6:
    %brsyi2=br label %192

.preheader1.lr.ph:
    %brsyi1=br label %.preheader1

192:

.preheader1:
    %17=philoopdata i32 pred %189 %6 %17
    %18=philoopdata ptr pred %189 %7 %18
    %19=philoopdata ptr pred %189 %8 %19
    %.0414=philoopdata i32 pred %189 %5 %40
    %20=philoopcontrol i32 pred %189 %14 %41
    %21=philoopcontrol i32 pred %189 %11 %42
    %22=sgeq i32  0 %17
    %23=loopout i32 pred %22 %.0414
    %24=loopout reverse i1 pred %22 1
    %brsyi3=br i1 %22 label %.preheader1._crit_edge label %Flow4

Flow4:
    %25=phibranchdata i32 pred %22 %.pre 0
    %26=phibranchdata i1 pred %22 0 %24
    %27=eq i1  1 %26
    %28=loopout i32 pred %27 0
    %29=loopout i32 pred %27 %.0414
    %30=loopout i32 pred %27 %17
    %31=loopout ptr pred %27 %18
    %32=loopout ptr pred %27 %19
    %33=loopout reverse i32 pred %27 %25
    %34=gen i32 pred %21 1
    %35=bor reverse i32 pred %27 %34 0
    %36=bor i32 pred %27 %34 0
    %37=gen i32 pred %20 1
    %38=bor reverse i32 pred %27 %37 0
    %39=bor i32 pred %27 %37 0
    %brsyi5=br i1 %27 label %.lr.ph12 label %Flow5

.preheader1._crit_edge:
    %.pre=mul i32  2 %23
    %brsyi4=br label %Flow4

Flow5:
    %40=phibranchdata i32 pred %27 %185 %33
    %41=phibranchcontrol i32 pred %27 %187 %38
    %42=phibranchcontrol i32 pred %27 %186 %35
    %brsyi7=br label %188

.lr.ph12:
    %brsyi6=br label %43

188:
    %189=slt i32  %40 %17
    %brsyi31=br i1 %189 label %.preheader1 label %._crit_edge15

43:
    %44=philoopdata i32 pred %184 %29 %44
    %45=philoopdata i32 pred %184 %30 %45
    %46=philoopdata ptr pred %184 %31 %46
    %47=philoopdata ptr pred %184 %32 %47
    %.0311=philoopdata i32 pred %184 %28 %53
    %48=philoopcontrol i32 pred %184 %39 %128
    %49=philoopcontrol i32 pred %184 %36 %129
    %50=add i32  %.0311 %44
    %51=sub i32  %50 1
    %52=mul i32  2 %44
    %53=add i32  %.0311 %52
    %54=sub i32  %53 1
    %55=slt i32  %54 %45
    %borsyi8=bor i32 pred %55 %54 0
    %borsyi9=loopout reverse i32 pred %55 %45
    %.=phibranchdata i32 pred %55 %borsyi8 %borsyi9
    %56=sleq i32  %.0311 %51
    %57=loopout i32 pred %56 %.0311
    %58=loopout ptr pred %56 %46
    %59=loopout ptr pred %56 %47
    %60=loopout i32 pred %56 %51
    %61=gen i32 pred %49 1
    %62=bor reverse i32 pred %56 %61 0
    %63=bor i32 pred %56 %61 0
    %64=gen i32 pred %48 1
    %65=bor reverse i32 pred %56 %64 0
    %66=bor i32 pred %56 %64 0
    %brsyi10=br i1 %56 label %.lr.ph label %Flow3

._crit_edge15:
    %brsyi32=br label %Flow6

Flow3:
    %67=phibranchcontrol i32 pred %56 %83 %65
    %68=phibranchcontrol i32 pred %56 %82 %62
    %brsyi12=br label %84

.lr.ph:
    %brsyi11=br label %69

84:
    %85=sleq i32  %50 %.
    %86=loopout i32 pred %85 %50
    %87=loopout ptr pred %85 %46
    %88=loopout i32 pred %85 %.
    %89=loopout ptr pred %85 %47
    %90=gen i32 pred %68 1
    %91=bor reverse i32 pred %85 %90 0
    %92=bor i32 pred %85 %90 0
    %93=gen i32 pred %67 1
    %94=bor reverse i32 pred %85 %93 0
    %95=bor i32 pred %85 %93 0
    %brsyi15=br i1 %85 label %.lr.ph4 label %Flow2

69:
    %70=philoopdata ptr pred %81 %58 %70
    %71=philoopdata ptr pred %81 %59 %71
    %72=philoopdata i32 pred %81 %60 %72
    %.051=philoopdata i32 pred %81 %57 %80
    %73=philoopcontrol i32 pred %81 %66 %79
    %74=philoopcontrol i32 pred %81 %63 %77
    %76=add ptr  %.051 %70
    %77=loadi i32 pred %74 %76
    %78=add ptr  %.051 %71
    %79=storei i32 pred %73 %77 %78
    %80=add i32  %.051 1
    %81=sleq i32  %80 %72
    %82=loopout reverse i32 pred %81 %77
    %83=loopout reverse i32 pred %81 %79
    %brsyi13=br i1 %81 label %69 label %._crit_edge

Flow2:
    %107=phibranchcontrol i32 pred %85 %127 %94
    %108=phibranchcontrol i32 pred %85 %126 %91
    %brsyi20=br label %.preheader

.lr.ph4:
    %brsyi16=br label %109

._crit_edge:
    %brsyi14=br label %Flow3

.preheader:
    %96=sleq i32  %.0311 %.
    %97=loopout i32 pred %96 %.0311
    %98=loopout i32 pred %96 %.
    %99=loopout ptr pred %96 %47
    %100=loopout ptr pred %96 %46
    %101=gen i32 pred %108 1
    %102=bor reverse i32 pred %96 %101 0
    %103=bor i32 pred %96 %101 0
    %104=gen i32 pred %107 1
    %105=bor reverse i32 pred %96 %104 0
    %106=bor i32 pred %96 %104 0
    %brsyi18=br i1 %96 label %.lr.ph9 label %Flow1

109:
    %110=philoopdata ptr pred %125 %87 %110
    %111=philoopdata i32 pred %125 %86 %111
    %112=philoopdata i32 pred %125 %88 %112
    %113=philoopdata ptr pred %125 %89 %113
    %.022=philoopdata i32 pred %125 %86 %124
    %114=philoopcontrol i32 pred %125 %95 %123
    %115=philoopcontrol i32 pred %125 %92 %118
    %117=add ptr  %.022 %110
    %118=loadi i32 pred %115 %117
    %119=add i32  %111 %112
    %120=sub i32  %119 %.022
    %122=add ptr  %120 %113
    %123=storei i32 pred %114 %118 %122
    %124=add i32  %.022 1
    %125=sleq i32  %124 %112
    %126=loopout reverse i32 pred %125 %118
    %127=loopout reverse i32 pred %125 %123
    %brsyi21=br i1 %125 label %109 label %..preheader_crit_edge

Flow1:
    %128=phibranchcontrol i32 pred %96 %182 %105
    %129=phibranchcontrol i32 pred %96 %181 %102
    %brsyi22=br label %183

.lr.ph9:
    %brsyi19=br label %130

..preheader_crit_edge:
    %brsyi17=br label %Flow2

183:
    %184=slt i32  %53 %45
    %185=loopout reverse i32 pred %184 %52
    %186=loopout reverse i32 pred %184 %129
    %187=loopout reverse i32 pred %184 %128
    %brsyi29=br i1 %184 label %43 label %._crit_edge13

130:
    %.018=philoopdata i32 pred %180 %97 %179
    %.17=philoopdata i32 pred %180 %98 %.2
    %131=philoopdata ptr pred %180 %99 %131
    %132=philoopdata ptr pred %180 %100 %132
    %133=philoopdata i32 pred %180 %98 %133
    %.165=philoopdata i32 pred %180 %97 %.27
    %134=philoopcontrol i32 pred %180 %106 %141addedMerge1
    %135=philoopcontrol i32 pred %180 %103 %178
    %137=add ptr  %.17 %131
    %138=loadi i32 pred %134 %137
    %140=add ptr  %.165 %131
    %141=loadi i32 pred %134 %140
    %141addedMerge1=mergepred i32  %138 %141
    %142=sgeq i32  %138 %141
    %143=loopout i32 pred %142 %.018
    %144=loopout ptr pred %142 %132
    %145=loopout i32 pred %142 %141
    %146=loopout i32 pred %142 %.165
    %147=loopout i32 pred %142 %.17
    %148=loopout reverse i1 pred %142 1
    %149=gen i32 pred %135 1
    %150=bor reverse i32 pred %142 %149 0
    %151=bor i32 pred %142 %149 0
    %brsyi23=br i1 %142 label %172 label %Flow

._crit_edge13:
    %brsyi30=br label %Flow5

172:
    %174=add ptr  %143 %144
    %175=storei i32 pred %151 %145 %174
    %176=add i32  %146 1
    %brsyi26=br label %Flow

Flow:
    %152=phibranchdata i32 pred %142 %147 0
    %153=phibranchdata i32 pred %142 %176 0
    %154=phibranchdata i1 pred %142 0 %148
    %155=phibranchcontrol i32 pred %142 %175 %150
    %156=eq i1  1 %154
    %157=loopout i32 pred %156 %.018
    %158=loopout ptr pred %156 %132
    %159=loopout i32 pred %156 %138
    %160=loopout i32 pred %156 %.17
    %161=loopout i32 pred %156 %.165
    %162=loopout reverse i32 pred %156 %153
    %163=loopout reverse i32 pred %156 %152
    %164=gen i32 pred %155 1
    %165=bor reverse i32 pred %156 %164 0
    %166=bor i32 pred %156 %164 0
    %brsyi24=br i1 %156 label %167 label %177

177:
    %.27=phibranchdata i32 pred %156 %161 %162
    %.2=phibranchdata i32 pred %156 %171 %163
    %178=phibranchcontrol i32 pred %156 %170 %165
    %179=add i32  %.018 1
    %180=sleq i32  %179 %133
    %181=loopout reverse i32 pred %180 %178
    %182=loopout reverse i32 pred %180 %141addedMerge1
    %brsyi27=br i1 %180 label %130 label %._crit_edge10

167:
    %169=add ptr  %157 %158
    %170=storei i32 pred %166 %159 %169
    %171=sub i32  %160 1
    %brsyi25=br label %177

._crit_edge10:
    %brsyi28=br label %Flow1

@mergesort end
