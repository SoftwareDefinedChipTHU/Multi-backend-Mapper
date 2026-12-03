def i32 @kmp with params: ptr %0, ptr %1, ptr %2, ptr %3, ptr %4, ptr %5, params end
entry:
    %5=loadi ptr  6
    %4=loadi ptr  5
    %3=loadi ptr  4
    %2=loadi ptr  3
    %1=loadi ptr  2
    %0=loadi ptr  1
    %7=storei i32  0 %3
    %8=storei i32  0 %2
    %9=storei i32  1 %5
    %10=gen i32 pred 1 0
    %11=gen i32 pred 1 1
    %12=gen i32 pred 1 0
    %13=gen i32 pred 1 0
    %14=gen i32 pred 1 0
    %brsyi0=br label %Flow13

Flow13:
    %brsyi1=br label %.preheader1.lr.ph

.preheader1.lr.ph:
    %brsyi2=br label %.preheader1

.preheader1:
    %15=philoopdata i32 pred %118 %10 %49
    %16=philoopdata i32 pred %118 %11 %116
    %17=philoopdata ptr pred %118 %0 %17
    %18=philoopdata ptr pred %118 %2 %18
    %19=philoopdata ptr pred %118 %5 %19
    %.04=philoopdata i32 pred %118 %12 %spec.select
    %20=philoopcontrol i32 pred %118 1 %109addedMerge1
    %21=philoopcontrol i32 pred %118 %9 %117
    %22=philoopcontrol i32 pred %118 %8 %114
    %23=sleq i32  %.04 0
    %24=loopout i32 pred %23 %16
    %25=loopout i32 pred %23 %.04
    %26=loopout i32 pred %23 %15
    %27=loopout reverse i1 pred %23 1
    %brsyi4=br i1 %23 label %.preheader1..critedge_crit_edge label %Flow11

Flow11:
    %28=phibranchdata i32 pred %23 %25 0
    %29=phibranchdata i64 pred %23 %24 0
    %30=phibranchdata i32 pred %23 %26 0
    %31=phibranchdata i1 pred %23 0 %27
    %32=eq i1  1 %31
    %33=loopout i32 pred %32 %16
    %34=loopout ptr pred %32 %17
    %35=loopout i32 pred %32 %15
    %36=loopout i32 pred %32 %.04
    %37=loopout ptr pred %32 %18
    %38=loopout reverse i32 pred %32 %28
    %39=loopout reverse i64 pred %32 %29
    %40=loopout reverse i32 pred %32 %30
    %41=gen i32 pred %22 1
    %42=bor reverse i32 pred %32 %41 0
    %43=bor i32 pred %32 %41 0
    %44=gen i32 pred %20 1
    %45=bor reverse i32 pred %32 %44 0
    %46=bor i32 pred %32 %44 0
    %brsyi6=br i1 %32 label %.lr.ph label %Flow12

.preheader1..critedge_crit_edge:
    %brsyi5=br label %Flow11

Flow12:
    %47=phibranchdata i32 pred %32 %102 %38
    %48=phibranchdata i64 pred %32 %103 %39
    %49=phibranchdata i32 pred %32 %85 %40
    %50=phibranchcontrol i8 pred %32 %92 %45
    %51=phibranchcontrol i32 pred %32 %91 %42
    %brsyi8=br label %.critedge

.lr.ph:
    %.phi.trans.insert3=add ptr  %33 %34
    %.pre4=loadi i8 pred %46 %.phi.trans.insert3
    %brsyi7=br label %52

.critedge:
    %105=add ptr  %47 %17
    %106=loadi i8 pred %50 %105
    %108=add ptr  %48 %17
    %109=loadi i8 pred %50 %108
    %109addedMerge1=mergepred i32  %106 %109
    %111=eq i32  %106 %109
    %112=add i32  %47 1
    %borsyi17=bor i32 pred %111 %112 0
    %borsyi18=loopout reverse i32 pred %111 %47
    %spec.select=phibranchdata i32 pred %111 %borsyi17 %borsyi18
    %113=add ptr  %48 %18
    %114=storei i32 pred %51 %spec.select %113
    %115=loadi i32 pred %21 %19
    %116=add i32  %115 1
    %117=storei i32 pred %115 %116 %19
    %118=slt i32  %116 4
    %119=loopout reverse i32 pred %118 %114
    %120=loopout reverse i32 pred %118 %117
    %121=loopout reverse i8 pred %118 %109addedMerge1
    %brsyi19=br i1 %118 label %.preheader1 label %._crit_edge

52:
    %53=philoopdata i32 pred %83 %35 %77
    %54=philoopdata ptr pred %83 %34 %54
    %55=philoopdata i8 pred %83 %.pre4 %55
    %56=philoopdata ptr pred %83 %37 %56
    %57=philoopdata i64 pred %83 %33 %57
    %.11=philoopdata i32 pred %83 %36 %78
    %58=philoopcontrol i8 pred %83 %.pre4 %62
    %59=philoopcontrol i32 pred %83 %43 %82
    %61=add ptr  %.11 %54
    %62=loadi i8 pred %58 %61
    %65=uneq i32  %62 %55
    %66=loopout ptr pred %65 %56
    %67=loopout i64 pred %65 %57
    %68=loopout reverse i1 pred %65 1
    %69=loopout reverse i32 pred %65 %53
    %70=gen i32 pred %59 1
    %71=bor reverse i32 pred %65 %70 0
    %72=bor i32 pred %65 %70 0
    %brsyi9=br i1 %65 label %73 label %Flow7

._crit_edge:
    %brsyi20=br label %Flow14

Flow7:
    %77=phibranchdata i32 pred %65 %75 %69
    %78=phibranchdata i32 pred %65 %75 0
    %79=phibranchdata i1 pred %65 %76 1
    %80=phibranchdata i1 pred %65 %76 0
    %81=phibranchdata i1 pred %65 0 %68
    %82=phibranchcontrol i32 pred %65 %75 %71
    %83=bxor i1  1 %79
    %84=loopout reverse i32 pred %83 %.11
    %85=loopout reverse i32 pred %83 %77
    %86=loopout reverse i32 pred %83 %78
    %87=loopout reverse i1 pred %83 %80
    %88=eq i1  1 %87
    %89=loopout reverse i1 pred %83 %81
    %90=eq i1  1 %89
    %91=loopout reverse i32 pred %83 %82
    %92=loopout reverse i8 pred %83 %62
    %brsyi11=br i1 %83 label %52 label %Flow8

73:
    %74=add ptr  %67 %66
    %75=loadi i32 pred %72 %74
    %76=sleq i32  %75 0
    %brsyi10=br label %Flow7

Flow14:
    %brsyi3=br label %122

Flow8:
    %93=loopout i32 pred %90 %84
    %94=loopout i64 pred %90 %33
    %95=loopout reverse i32 pred %90 %86
    %brsyi12=br i1 %90 label %..critedge_crit_edge label %Flow9

122:
    %123=storei i32 pred %120 0 %5
    %124=storei i32  0 %4
    %brsyi21=br label %Flow5

Flow9:
    %96=phibranchdata i32 pred %90 %93 %95
    %97=phibranchdata i64 pred %90 %94 0
    %98=loopout i32 pred %88 %85
    %99=loopout i64 pred %88 %33
    %100=loopout reverse i32 pred %88 %96
    %101=loopout reverse i64 pred %88 %97
    %brsyi14=br i1 %88 label %..critedge_crit_edge2 label %Flow10

..critedge_crit_edge:
    %brsyi13=br label %Flow9

Flow5:
    %brsyi22=br label %.preheader.lr.ph

Flow10:
    %102=phibranchdata i32 pred %88 %98 %100
    %103=phibranchdata i64 pred %88 %99 %101
    %brsyi16=br label %Flow12

..critedge_crit_edge2:
    %brsyi15=br label %Flow10

.preheader.lr.ph:
    %brsyi23=br label %.preheader

.preheader:
    %125=philoopdata i32 pred %300 %13 %168
    %126=philoopdata ptr pred %300 %5 %126
    %127=philoopdata ptr pred %300 %0 %127
    %128=philoopdata ptr pred %300 %4 %128
    %129=philoopdata ptr pred %300 %1 %129
    %130=philoopdata ptr pred %300 %2 %130
    %131=philoopdata ptr pred %300 %3 %131
    %132=philoopdata i32 pred %300 %14 %298
    %133=philoopcontrol i32 pred %300 1 %255
    %134=philoopcontrol i32 pred %300 %124 %299
    %135=philoopcontrol i8 pred %300 %121 %251
    %136=philoopcontrol i32 pred %300 %123 %294
    %137=philoopcontrol i32 pred %300 %119 %295
    %138=philoopcontrol i32 pred %300 %7 %296
    %139=loadi i32 pred %136 %126
    %140=sgt i32  %139 0
    %141=loopout i32 pred %140 %125
    %142=loopout i32 pred %140 %139
    %143=loopout ptr pred %140 %127
    %144=loopout ptr pred %140 %128
    %145=loopout ptr pred %140 %129
    %146=loopout ptr pred %140 %130
    %147=loopout ptr pred %140 %126
    %148=loopout reverse i32 pred %140 %139
    %149=loopout reverse i32 pred %140 %132
    %150=loopout reverse i32 pred %140 %125
    %151=gen i32 pred %137 1
    %152=bor reverse i32 pred %140 %151 0
    %153=bor i32 pred %140 %151 0
    %154=gen i32 pred %139 1
    %155=bor i32 pred %140 %154 0
    %156=bor reverse i32 pred %140 %154 0
    %157=gen i32 pred %135 1
    %158=bor reverse i32 pred %140 %157 0
    %159=bor i32 pred %140 %157 0
    %160=gen i32 pred %134 1
    %161=bor reverse i32 pred %140 %160 0
    %162=bor i32 pred %140 %160 0
    %163=gen i32 pred %133 1
    %164=bor reverse i32 pred %140 %163 0
    %165=bor i32 pred %140 %163 0
    %brsyi25=br i1 %140 label %.lr.ph5 label %Flow4

Flow4:
    %166=phibranchdata i32 pred %140 %246 %148
    %167=phibranchdata i32 pred %140 %247 %149
    %168=phibranchdata i32 pred %140 %223 %150
    %169=phibranchcontrol i8 pred %140 %233 %164
    %170=phibranchcontrol i32 pred %140 %248 %161
    %171=phibranchcontrol i8 pred %140 %231 %158
    %172=phibranchcontrol i32 pred %140 %230 %156
    %173=phibranchcontrol i32 pred %140 %229 %152
    %brsyi27=br label %.critedge2

.lr.ph5:
    %brsyi26=br label %174

.critedge2:
    %250=add ptr  %166 %127
    %251=loadi i8 pred %171 %250
    %254=add ptr  %167 %129
    %255=loadi i8 pred %169 %254
    %257=eq i32  %251 %255
    %258=loopout i32 pred %257 %166
    %259=loopout ptr pred %257 %126
    %260=loopout reverse i32 pred %257 %166
    %261=gen i32 pred %172 1
    %262=bor reverse i32 pred %257 %261 0
    %263=bor i32 pred %257 %261 0
    %brsyi36=br i1 %257 label %264 label %267

174:
    %175=philoopdata i32 pred %220 %141 %213
    %176=philoopdata ptr pred %220 %143 %176
    %177=philoopdata ptr pred %220 %144 %177
    %178=philoopdata ptr pred %220 %145 %178
    %179=philoopdata ptr pred %220 %146 %179
    %180=philoopdata ptr pred %220 %147 %180
    %181=philoopdata i32 pred %220 %142 %214
    %182=philoopcontrol i32 pred %220 %165 %194
    %183=philoopcontrol i32 pred %220 %162 %191
    %184=philoopcontrol i32 pred %220 %159 %189
    %185=philoopcontrol i32 pred %220 %155 %218
    %186=philoopcontrol i32 pred %220 %153 %219
    %188=add ptr  %181 %176
    %189=loadi i8 pred %184 %188
    %191=loadi i32 pred %183 %177
    %193=add ptr  %191 %178
    %194=loadi i8 pred %182 %193
    %196=uneq i32  %189 %194
    %197=loopout ptr pred %196 %179
    %198=loopout i64 pred %196 %181
    %199=loopout ptr pred %196 %180
    %200=loopout reverse i1 pred %196 1
    %201=loopout reverse i32 pred %196 %175
    %202=gen i32 pred %186 1
    %203=bor reverse i32 pred %196 %202 0
    %204=bor i32 pred %196 %202 0
    %205=gen i32 pred %185 1
    %206=bor reverse i32 pred %196 %205 0
    %207=bor i32 pred %196 %205 0
    %brsyi28=br i1 %196 label %208 label %Flow

267:
    %268=phibranchdata i32 pred %257 %265 %260
    %269=phibranchcontrol i32 pred %257 %266 %262
    %270=sgeq i32  %268 4
    %271=loopout ptr pred %270 %131
    %272=loopout ptr pred %270 %126
    %273=loopout ptr pred %270 %130
    %274=gen i32 pred %138 1
    %275=bor reverse i32 pred %270 %274 0
    %276=bor i32 pred %270 %274 0
    %277=gen i32 pred %173 1
    %278=bor reverse i32 pred %270 %277 0
    %279=bor i32 pred %270 %277 0
    %280=gen i32 pred %269 1
    %281=bor reverse i32 pred %270 %280 0
    %282=bor i32 pred %270 %280 0
    %brsyi38=br i1 %270 label %283 label %293

264:
    %265=add i32  %258 1
    %266=storei i32 pred %263 %265 %259
    %brsyi37=br label %267

Flow:
    %213=phibranchdata i32 pred %196 %210 %201
    %214=phibranchdata i32 pred %196 %210 0
    %215=phibranchdata i1 pred %196 %212 1
    %216=phibranchdata i1 pred %196 %212 0
    %217=phibranchdata i1 pred %196 0 %200
    %218=phibranchcontrol i32 pred %196 %211 %206
    %219=phibranchcontrol i32 pred %196 %210 %203
    %220=bxor i1  1 %215
    %221=loopout reverse i32 pred %220 %181
    %222=loopout reverse i32 pred %220 %191
    %223=loopout reverse i32 pred %220 %213
    %224=loopout reverse i32 pred %220 %214
    %225=loopout reverse i1 pred %220 %216
    %226=eq i1  1 %225
    %227=loopout reverse i1 pred %220 %217
    %228=eq i1  1 %227
    %229=loopout reverse i32 pred %220 %219
    %230=loopout reverse i32 pred %220 %218
    %231=loopout reverse i8 pred %220 %189
    %232=loopout reverse i32 pred %220 %191
    %233=loopout reverse i8 pred %220 %194
    %brsyi30=br i1 %220 label %174 label %Flow1

208:
    %209=add ptr  %198 %197
    %210=loadi i32 pred %204 %209
    %211=storei i32 pred %207 %210 %199
    %212=sleq i32  %210 0
    %brsyi29=br label %Flow

293:
    %294=phibranchcontrol i32 pred %270 %292 %281
    %295=phibranchcontrol i32 pred %270 %291 %278
    %296=phibranchcontrol i32 pred %270 %286 %275
    %297=loadi i32 pred %170 %128
    %298=add i32  %297 1
    %299=storei i32 pred %297 %298 %128
    %300=slt i32  %298 8
    %brsyi40=br i1 %300 label %.preheader label %._crit_edge7

283:
    %284=loadi i32 pred %276 %271
    %285=add i32  %284 1
    %286=storei i32 pred %284 %285 %271
    %287=loadi i32 pred %282 %272
    %288=sub i32  %287 1
    %290=add ptr  %288 %273
    %291=loadi i32 pred %279 %290
    %292=storei i32 pred %287 %291 %272
    %brsyi39=br label %293

Flow1:
    %234=loopout i32 pred %228 %221
    %235=loopout i32 pred %228 %222
    %236=loopout reverse i32 pred %228 %224
    %brsyi31=br i1 %228 label %..critedge2_crit_edge label %Flow2

._crit_edge7:
    %brsyi41=br label %Flow6

Flow2:
    %237=phibranchdata i32 pred %228 %234 %236
    %238=phibranchdata i32 pred %228 %235 0
    %239=loopout ptr pred %226 %144
    %240=loopout i32 pred %226 %223
    %241=loopout reverse i32 pred %226 %237
    %242=loopout reverse i32 pred %226 %238
    %243=gen i32 pred %232 1
    %244=bor reverse i32 pred %226 %243 0
    %245=bor i32 pred %226 %243 0
    %brsyi33=br i1 %226 label %..critedge2_crit_edge6 label %Flow3

..critedge2_crit_edge:
    %brsyi32=br label %Flow2

Flow6:
    %brsyi24=br label %307

Flow3:
    %246=phibranchdata i32 pred %226 %240 %241
    %247=phibranchdata i32 pred %226 %.pre %242
    %248=phibranchcontrol i32 pred %226 %.pre %244
    %brsyi35=br label %Flow4

..critedge2_crit_edge6:
    %.pre=loadi i32 pred %245 %239
    %brsyi34=br label %Flow3

307:

@kmp end
