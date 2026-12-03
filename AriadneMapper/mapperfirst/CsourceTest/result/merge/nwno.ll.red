def void @needwun with params: ptr %0, ptr %1, ptr %2, ptr %3, ptr %4, ptr %5, i32 %6, i32 %7, params end
entry:
    %7=loadi i32  8
    %6=loadi i32  7
    %5=loadi ptr  6
    %4=loadi ptr  5
    %3=loadi ptr  4
    %2=loadi ptr  3
    %1=loadi ptr  2
    %0=loadi ptr  1
    %9=add i32  %6 1
    %10=slt i32  0 %9
    %11=loopout i32 pred %10 0
    %12=loopout ptr pred %10 %4
    %13=loopout i32 pred %10 %9
    %14=gen i32 pred 1 1
    %15=bor reverse i32 pred %10 %14 0
    %16=bor i32 pred %10 %14 0
    %brsyi0=br i1 %10 label %.lr.ph label %Flow9

Flow9:
    %26=phibranchcontrol i32 pred %10 %37 %15
    %brsyi5=br label %.preheader5

.lr.ph:
    %brsyi1=br label %27

.preheader5:
    %17=add i32  %7 1
    %18=slt i32  0 %17
    %19=loopout i32 pred %18 0
    %20=loopout i32 pred %18 %9
    %21=loopout ptr pred %18 %4
    %22=loopout i32 pred %18 %17
    %23=gen i32 pred %26 1
    %24=bor reverse i32 pred %18 %23 0
    %25=bor i32 pred %18 %23 0
    %brsyi3=br i1 %18 label %.lr.ph3 label %Flow8

27:
    %28=philoopdata ptr pred %36 %12 %28
    %29=philoopdata i32 pred %36 %13 %29
    %.0111=philoopdata i32 pred %36 %11 %35
    %30=philoopcontrol i32 pred %36 %16 %34
    %31=mul i32  %.0111 -1
    %33=add ptr  %.0111 %28
    %34=storei i32 pred %30 %31 %33
    %35=add i32  %.0111 1
    %36=slt i32  %35 %29
    %37=loopout reverse i32 pred %36 %34
    %brsyi6=br i1 %36 label %27 label %..preheader5_crit_edge

Flow8:
    %58=phibranchcontrol i32 pred %18 %71 %24
    %brsyi10=br label %.preheader4

.lr.ph3:
    %brsyi4=br label %59

..preheader5_crit_edge:
    %brsyi2=br label %Flow9

.preheader4:
    %38=slt i32  1 %17
    %39=loopout i32 pred %38 1
    %40=loopout i32 pred %38 %9
    %41=loopout ptr pred %38 %0
    %42=loopout ptr pred %38 %1
    %43=loopout ptr pred %38 %4
    %44=loopout ptr pred %38 %5
    %45=loopout i32 pred %38 %17
    %46=gen i32 pred %58 1
    %48=bor i32 pred %38 %46 0
    %49=gen i32 pred 1 1
    %50=bor reverse i32 pred %38 %49 0
    %51=bor i32 pred %38 %49 0
    %52=gen i32 pred 1 1
    %53=bor reverse i32 pred %38 %52 0
    %54=bor i32 pred %38 %52 0
    %55=gen i32 pred 1 1
    %56=bor reverse i32 pred %38 %55 0
    %57=bor i32 pred %38 %55 0
    %brsyi8=br i1 %38 label %.preheader3.lr.ph label %Flow7

59:
    %60=philoopdata i32 pred %70 %20 %60
    %61=philoopdata ptr pred %70 %21 %61
    %62=philoopdata i32 pred %70 %22 %62
    %.092=philoopdata i32 pred %70 %19 %69
    %63=philoopcontrol i32 pred %70 %25 %68
    %64=mul i32  %.092 -1
    %65=mul i32  %.092 %60
    %67=add ptr  %65 %61
    %68=storei i32 pred %63 %64 %67
    %69=add i32  %.092 1
    %70=slt i32  %69 %62
    %71=loopout reverse i32 pred %70 %68
    %brsyi11=br i1 %70 label %59 label %..preheader4_crit_edge

Flow7:
    %72=phibranchcontrol i32 pred %38 %200 %56
    %73=phibranchcontrol i8 pred %38 %199 %53
    %74=phibranchcontrol i8 pred %38 %198 %50
    %brsyi12=br label %.preheader2

.preheader3.lr.ph:
    %brsyi9=br label %.preheader3

..preheader4_crit_edge:
    %brsyi7=br label %Flow8

.preheader2:
    %106=sgt i32  %6 0
    %107=sgt i32  %7 0
    %borsyi16=loopout reverse i1 pred %106 %107
    %spec.select7=phibranchdata i1 pred %106 1 %borsyi16
    %108=eq i1  1 %spec.select7
    %109=loopout i32 pred %108 0
    %110=loopout i32 pred %108 %7
    %111=loopout i32 pred %108 %6
    %112=loopout i32 pred %108 %9
    %113=loopout ptr pred %108 %5
    %114=loopout ptr pred %108 %0
    %115=loopout ptr pred %108 %1
    %116=loopout ptr pred %108 %2
    %117=loopout ptr pred %108 %3
    %118=gen i32 pred %74 1
    %120=bor i32 pred %108 %118 0
    %121=gen i32 pred %73 1
    %123=bor i32 pred %108 %121 0
    %124=gen i32 pred %72 1
    %126=bor i32 pred %108 %124 0
    %127=gen i32 pred 1 1
    %128=bor reverse i32 pred %108 %127 0
    %129=bor i32 pred %108 %127 0
    %130=gen i32 pred 1 1
    %131=bor reverse i32 pred %108 %130 0
    %132=bor i32 pred %108 %130 0
    %brsyi17=br i1 %108 label %.lr.ph12 label %Flow5

.preheader3:
    %76=philoopdata i32 pred %196 %40 %76
    %77=philoopdata ptr pred %196 %41 %77
    %78=philoopdata ptr pred %196 %42 %78
    %79=philoopdata ptr pred %196 %43 %79
    %80=philoopdata ptr pred %196 %44 %80
    %81=philoopdata i32 pred %196 %45 %81
    %.1106=philoopdata i32 pred %196 %39 %195
    %82=philoopcontrol i32 pred %196 %57 %133
    %83=philoopcontrol i32 pred %196 %54 %134
    %84=philoopcontrol i32 pred %196 %51 %135
    %85=philoopcontrol i32 pred %196 %48 %136
    %86=slt i32  1 %76
    %87=loopout i32 pred %86 1
    %88=loopout ptr pred %86 %77
    %89=loopout i32 pred %86 %.1106
    %90=loopout ptr pred %86 %78
    %91=loopout i32 pred %86 %76
    %92=loopout ptr pred %86 %79
    %93=loopout ptr pred %86 %80
    %94=gen i32 pred %85 1
    %95=bor reverse i32 pred %86 %94 0
    %96=bor i32 pred %86 %94 0
    %97=gen i32 pred %84 1
    %98=bor reverse i32 pred %86 %97 0
    %99=bor i32 pred %86 %97 0
    %100=gen i32 pred %83 1
    %101=bor reverse i32 pred %86 %100 0
    %102=bor i32 pred %86 %100 0
    %103=gen i32 pred %82 1
    %104=bor reverse i32 pred %86 %103 0
    %105=bor i32 pred %86 %103 0
    %brsyi13=br i1 %86 label %.lr.ph5 label %Flow6

Flow5:
    %209=phibranchdata i32 pred %108 %304 0
    %210=phibranchdata i32 pred %108 %303 0
    %211=phibranchcontrol i32 pred %108 %309 %131
    %212=phibranchcontrol i32 pred %108 %308 %128
    %brsyi33=br label %.preheader1

.lr.ph12:
    %brsyi18=br label %216

Flow6:
    %133=phibranchcontrol i32 pred %86 %193 %104
    %134=phibranchcontrol i8 pred %86 %192 %101
    %135=phibranchcontrol i8 pred %86 %191 %98
    %136=phibranchcontrol i32 pred %86 %190 %95
    %brsyi19=br label %194

.lr.ph5:
    %brsyi14=br label %137

.preheader1:
    %201=add i32  %6 %7
    %202=slt i32  %210 %201
    %203=loopout i32 pred %202 %210
    %204=loopout ptr pred %202 %2
    %205=loopout i32 pred %202 %201
    %206=gen i32 pred %212 1
    %208=bor i32 pred %202 %206 0
    %brsyi31=br i1 %202 label %.lr.ph15 label %Flow1

216:
    %.0511=philoopdata i32 pred %302 %109 %296
    %.0710=philoopdata i32 pred %302 %109 %292
    %.29=philoopdata i32 pred %302 %110 %.3
    %217=philoopdata i32 pred %302 %112 %217
    %218=philoopdata ptr pred %302 %113 %218
    %219=philoopdata ptr pred %302 %114 %219
    %220=philoopdata ptr pred %302 %115 %220
    %221=philoopdata ptr pred %302 %116 %221
    %222=philoopdata ptr pred %302 %117 %222
    %.2138=philoopdata i32 pred %302 %111 %.314
    %223=philoopcontrol i32 pred %302 %132 %299
    %224=philoopcontrol i32 pred %302 %129 %295
    %225=philoopcontrol i32 pred %302 %126 %232
    %226=philoopcontrol i32 pred %302 %123 %240
    %227=philoopcontrol i32 pred %302 %120 %236
    %228=mul i32  %.29 %217
    %229=add i32  %228 %.2138
    %231=add ptr  %229 %218
    %232=loadi i8 pred %225 %231
    %233=sub i32  %.2138 1
    %235=add ptr  %233 %219
    %236=loadi i8 pred %227 %235
    %237=sub i32  %.29 1
    %239=add ptr  %237 %220
    %240=loadi i8 pred %226 %239
    %242=uneq i32  %232 92
    %248=loopout reverse i1 pred %242 1
    %brsyi34=br i1 %242 label %266 label %Flow4

194:
    %195=add i32  %.1106 1
    %196=slt i32  %195 %81
    %198=loopout reverse i8 pred %196 %135
    %199=loopout reverse i8 pred %196 %134
    %200=loopout reverse i32 pred %196 %133
    %brsyi29=br i1 %196 label %.preheader3 label %..preheader2_crit_edge

137:
    %138=philoopdata ptr pred %189 %88 %138
    %139=philoopdata i32 pred %189 %89 %139
    %140=philoopdata ptr pred %189 %90 %140
    %141=philoopdata i32 pred %189 %91 %141
    %142=philoopdata ptr pred %189 %92 %142
    %143=philoopdata ptr pred %189 %93 %143
    %.1124=philoopdata i32 pred %189 %87 %188
    %144=philoopcontrol i32 pred %189 %105 %187
    %145=philoopcontrol i32 pred %189 %102 %156
    %146=philoopcontrol i32 pred %189 %99 %151
    %147=philoopcontrol i32 pred %189 %96 %183
    %148=sub i32  %.1124 1
    %150=add ptr  %148 %138
    %151=loadi i8 pred %146 %150
    %153=sub i32  %139 1
    %155=add ptr  %153 %140
    %156=loadi i8 pred %145 %155
    %158=eq i32  %151 %156
    %borsyi20=loopout reverse i32 pred %158 -1
    %.=phibranchdata i32 pred %158 1 %borsyi20
    %159=mul i32  %153 %141
    %160=mul i32  %139 %141
    %161=add i32  %159 %148
    %163=add ptr  %161 %142
    %164=loadi i32 pred %147 %163
    %165=add i32  %164 %.
    %166=add i32  %159 %.1124
    %168=add ptr  %166 %142
    %169=loadi i32 pred %147 %168
    %170=add i32  %169 -1
    %171=add i32  %160 %148
    %173=add ptr  %171 %142
    %174=loadi i32 pred %147 %173
    %174addedMerge1=mergepred i32  %164 %169
    %174addedMerge2=mergepred i32  %174addedMerge1 %174
    %175=add i32  %174 -1
    %176=sgt i32  %170 %175
    %borsyi21=bor i32 pred %176 %170 0
    %borsyi22=loopout reverse i32 pred %176 %175
    %177=phibranchdata i32 pred %176 %borsyi21 %borsyi22
    %178=sgt i32  %165 %177
    %borsyi23=bor i32 pred %178 %165 0
    %borsyi24=loopout reverse i32 pred %178 %177
    %179=phibranchdata i32 pred %178 %borsyi23 %borsyi24
    %180=add i32  %160 %.1124
    %182=add ptr  %180 %142
    %183=storei i32 pred %174addedMerge2 %179 %182
    %184=eq i32  %179 %175
    %185=eq i32  %179 %170
    %borsyi25=loopout reverse i8 pred %185 92
    %.6=phibranchdata i8 pred %185 94 %borsyi25
    %borsyi26=loopout reverse i8 pred %184 %.6
    %.03=phibranchdata i8 pred %184 60 %borsyi26
    %186=add ptr  %180 %143
    %187=storei i8 pred %144 %.03 %186
    %188=add i32  %.1124 1
    %189=slt i32  %188 %141
    %190=loopout reverse i32 pred %189 %183
    %191=loopout reverse i8 pred %189 %151
    %192=loopout reverse i8 pred %189 %156
    %193=loopout reverse i32 pred %189 %187
    %brsyi27=br i1 %189 label %137 label %._crit_edge

Flow1:
    %brsyi47=br label %.preheader

.lr.ph15:
    %brsyi32=br label %318

266:
    %267=uneq merged 1 i32  mergepred %242 preverse 1 %232 60
    %268=loopout merged 1 i32 pred %267 mergepred %242 preverse 1 %.29
    %269=loopout merged 1 i8 pred %267 mergepred %242 preverse 1 %240
    %270=loopout merged 1 i32 pred %267 mergepred %242 preverse 1 %.2138
    %271=loopout reverse i1 pred %267 1
    %brsyi37=br i1 %267 label %285 label %Flow2

Flow4:
    %249=phibranchdata i8 pred %242 %287 0
    %250=phibranchdata i8 pred %242 %288 0
    %251=phibranchdata i32 pred %242 %289 0
    %252=phibranchdata i32 pred %242 %290 0
    %253=phibranchdata i1 pred %242 0 %248
    %254=eq i1  1 %253
    %257=loopout i8 pred %254 %236
    %258=loopout i8 pred %254 %240
    %259=loopout reverse i32 pred %254 %252
    %260=loopout reverse i32 pred %254 %251
    %261=loopout reverse i8 pred %254 %250
    %262=loopout reverse i8 pred %254 %249
    %brsyi35=br i1 %254 label %263 label %291

..preheader2_crit_edge:
    %brsyi15=br label %Flow7

._crit_edge:
    %brsyi28=br label %Flow6

.preheader:
    %310=slt i32  %209 %201
    %311=loopout i32 pred %310 %209
    %312=loopout ptr pred %310 %3
    %313=loopout i32 pred %310 %201
    %314=gen i32 pred %211 1
    %316=bor i32 pred %310 %314 0
    %brsyi45=br i1 %310 label %.lr.ph17 label %Flow

318:
    %319=philoopdata ptr pred %326 %204 %319
    %320=philoopdata i32 pred %326 %205 %320
    %.1814=philoopdata i32 pred %326 %203 %325
    %321=philoopcontrol i32 pred %326 %208 %324
    %323=add ptr  %.1814 %319
    %324=storei i8 pred %321 95 %323
    %325=add i32  %.1814 1
    %326=slt i32  %325 %320
    %brsyi48=br i1 %326 label %318 label %..preheader_crit_edge

285:
    %286=add i32  %268 -1
    %brsyi40=br label %Flow2

Flow2:
    %272=phibranchdata i8 pred %267 %269 0
    %273=phibranchdata i32 pred %267 %286 0
    %274=phibranchdata i32 pred %267 %270 0
    %275=phibranchdata i1 pred %267 0 %271
    %276=eq i1  1 %275
    %277=loopout merged 1 i32 pred %276 mergepred %242 preverse 1 %.2138
    %278=loopout merged 1 i8 pred %276 mergepred %242 preverse 1 %236
    %279=loopout merged 1 i32 pred %276 mergepred %242 preverse 1 %.29
    %280=loopout reverse i8 pred %276 %272
    %281=loopout reverse i32 pred %276 %273
    %282=loopout reverse i32 pred %276 %274
    %brsyi38=br i1 %276 label %283 label %Flow3

291:
    %.314=phibranchdata i32 pred %254 %264 %259
    %.3=phibranchdata i32 pred %254 %265 %260
    %.01=phibranchdata i8 pred %254 %257 %261
    %.0=phibranchdata i8 pred %254 %258 %262
    %292=add i32  %.0710 1
    %294=add ptr  %.0710 %221
    %295=storei i8 pred %224 %.01 %294
    %296=add i32  %.0511 1
    %298=add ptr  %.0511 %222
    %299=storei i8 pred %223 %.0 %298
    %300=sgt i32  %.314 0
    %301=sgt i32  %.3 0
    %borsyi42=loopout reverse i1 pred %300 %301
    %spec.select=phibranchdata i1 pred %300 1 %borsyi42
    %spec.select.inv=bxor i1  %spec.select 1
    %302=bxor i1  1 %spec.select.inv
    %303=loopout reverse i32 pred %302 %292
    %304=loopout reverse i32 pred %302 %296
    %308=loopout reverse i32 pred %302 %295
    %309=loopout reverse i32 pred %302 %299
    %brsyi43=br i1 %302 label %216 label %..preheader1_crit_edge

263:
    %264=add merged 1 i32  mergepred %254 preverse 1 %.2138 -1
    %265=add merged 1 i32  mergepred %254 preverse 1 %.29 -1
    %brsyi36=br label %291

Flow:
    %brsyi49=br label %339

.lr.ph17:
    %brsyi46=br label %329

..preheader_crit_edge:
    %brsyi44=br label %Flow1

Flow3:
    %287=phibranchdata i8 pred %276 45 %280
    %288=phibranchdata i8 pred %276 %278 45
    %289=phibranchdata i32 pred %276 %279 %281
    %290=phibranchdata i32 pred %276 %284 %282
    %brsyi41=br label %Flow4

283:
    %284=add i32  %277 -1
    %brsyi39=br label %Flow3

..preheader1_crit_edge:
    %brsyi30=br label %Flow5

339:

329:
    %330=philoopdata ptr pred %337 %312 %330
    %331=philoopdata i32 pred %337 %313 %331
    %.1616=philoopdata i32 pred %337 %311 %336
    %332=philoopcontrol i32 pred %337 %316 %335
    %334=add ptr  %.1616 %330
    %335=storei i8 pred %332 95 %334
    %336=add i32  %.1616 1
    %337=slt i32  %336 %331
    %brsyi50=br i1 %337 label %329 label %._crit_edge18

._crit_edge18:
    %brsyi51=br label %Flow

@needwun end
