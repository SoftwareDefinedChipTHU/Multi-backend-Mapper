@stepsizeTable=89xi32
@indexTable=16xi32
def void @adpcm_decoder with params: ptr %0, ptr %1, i32 %2, ptr %3, params end
entry:
    %3=loadi ptr  109
    %2=loadi i32  108
    %1=loadi ptr  107
    %0=loadi ptr  106
    %5=loadi i16  %3
    %7=add ptr  1 %3
    %8=loadi i8  %7
    %11=add ptr  1 %8
    %12=loadi i32  %11
    %12addedMerge1=mergepred i32  %5 %8
    %12addedMerge2=mergepred i32  %12addedMerge1 %12
    %13=sleq i32  %2 0
    %14=loopout i32 pred %13 %5
    %15=loopout i32 pred %13 %8
    %16=loopout reverse i1 pred %13 1
    %brsyi0=br i1 %13 label %._crit_edge1 label %Flow3

Flow3:
    %17=phibranchdata i32 pred %13 %15 0
    %18=phibranchdata i16 pred %13 %14 0
    %19=phibranchdata i1 pred %13 0 %16
    %20=eq i1  1 %19
    %21=loopout i32 pred %20 0
    %22=loopout i32 pred %20 0
    %23=loopout i32 pred %20 %2
    %24=loopout i32 pred %20 %8
    %25=loopout ptr pred %20 %0
    %26=loopout ptr pred %20 %1
    %27=loopout i32 pred %20 %12
    %28=loopout i32 pred %20 %5
    %29=loopout reverse i32 pred %20 %17
    %30=loopout reverse i16 pred %20 %18
    %31=gen i32 pred %12addedMerge2 1
    %32=bor reverse i32 pred %20 %31 0
    %33=bor i32 pred %20 %31 0
    %brsyi2=br i1 %20 label %.lr.ph label %Flow4

._crit_edge1:
    %brsyi1=br label %Flow3

Flow4:
    %34=phibranchdata i32 pred %20 %100 %29
    %35=phibranchdata i16 pred %20 %101 %30
    %36=phibranchcontrol i32 pred %20 %102 %32
    %brsyi4=br label %103

.lr.ph:
    %brsyi3=br label %37

103:
    %104=storei i16 pred %36 %35 %3
    %106=storei i8 pred %104 %34 %7

37:
    %.09=philoopdata i32 pred %99 %21 %65
    %.017=philoopdata i32 pred %99 %23 %98
    %.026=philoopdata i32 pred %99 %22 %.1
    %.035=philoopdata i32 pred %99 %24 %.2
    %.054=philoopdata ptr pred %99 %25 %.16
    %.073=philoopdata ptr pred %99 %26 %96
    %.0122=philoopdata i32 pred %99 %27 %94
    %.0131=philoopdata i32 pred %99 %28 %.215
    %38=philoopcontrol i32 pred %99 %33 %97
    %39=uneq i32  %.09 0
    %.inv=bxor i1  %39 1
    %41=loopout reverse i1 pred %.inv 1
    %42=gen i32 pred %38 1
    %43=bor reverse i32 pred %.inv %42 0
    %44=bor i32 pred %.inv %42 0
    %brsyi5=br i1 %.inv label %58 label %Flow

58:
    %59=add merged 2 ptr  mergepred %.inv preverse 1 1 %.054
    %60=loadi merged 1 i8 pred %44 mergepred %.inv preverse 1 %.054
    %62=bshr i32  %60 4
    %63=band i32  %62 15
    %brsyi8=br label %Flow

Flow:
    %45=phibranchdata i32 pred %.inv %60 0
    %46=phibranchdata ptr pred %.inv %59 0
    %47=phibranchdata i32 pred %.inv %63 0
    %48=phibranchdata i1 pred %.inv 0 %41
    %49=phibranchcontrol i8 pred %.inv %60 %43
    %50=eq i1  1 %48
    %51=loopout i32 pred %50 %.026
    %52=loopout ptr pred %50 %.054
    %53=loopout reverse i32 pred %50 %47
    %54=loopout reverse ptr pred %50 %46
    %55=loopout reverse i32 pred %50 %45
    %brsyi6=br i1 %50 label %56 label %64

64:
    %.011=phibranchdata i32 pred %50 %57 %53
    %.16=phibranchdata ptr pred %50 %52 %54
    %.1=phibranchdata i32 pred %50 %51 %55
    %65=bxor i1  %39 1
    %68=add ptr  90 %.011
    %69=loadi i32 pred %49 %68
    %70=add i32  %.035 %69
    %71=slt i32  %70 0
    %borsyi9=loopout reverse i32 pred %71 %70
    %spec.select=phibranchdata i32 pred %71 0 %borsyi9
    %72=sgt i32  %spec.select 88
    %borsyi10=loopout reverse i32 pred %72 %spec.select
    %.2=phibranchdata i32 pred %72 88 %borsyi10
    %73=band i32  %.011 8
    %74=band i32  %.011 7
    %75=bshr i32  %.0122 3
    %76=band i32  %74 4
    %77=uneq i32  %76 0
    %78=add i32  %75 %.0122
    %borsyi11=bor i32 pred %77 %78 0
    %borsyi12=loopout reverse i32 pred %77 %75
    %.08=phibranchdata i32 pred %77 %borsyi11 %borsyi12
    %79=band i32  %74 2
    %80=uneq i32  %79 0
    %81=bshr i32  %.0122 1
    %82=add i32  %.08 %81
    %borsyi13=bor i32 pred %80 %82 0
    %borsyi14=loopout reverse i32 pred %80 %.08
    %.19=phibranchdata i32 pred %80 %borsyi13 %borsyi14
    %83=band i32  %74 1
    %84=uneq i32  %83 0
    %85=bshr i32  %.0122 2
    %86=add i32  %.19 %85
    %borsyi15=bor i32 pred %84 %86 0
    %borsyi16=loopout reverse i32 pred %84 %.19
    %.210=phibranchdata i32 pred %84 %borsyi15 %borsyi16
    %87=uneq i32  %73 0
    %88=sub i32  %.0131 %.210
    %89=add i32  %.0131 %.210
    %borsyi17=bor i32 pred %87 %88 0
    %borsyi18=loopout reverse i32 pred %87 %89
    %.114=phibranchdata i32 pred %87 %borsyi17 %borsyi18
    %90=sgt i32  %.114 32767
    %91=slt i32  %.114 -32768
    %borsyi19=loopout reverse i32 pred %91 %.114
    %spec.select1=phibranchdata i32 pred %91 -32768 %borsyi19
    %borsyi20=loopout reverse i32 pred %90 %spec.select1
    %.215=phibranchdata i32 pred %90 32767 %borsyi20
    %93=add ptr  1 %.2
    %94=loadi i32 pred %49 %93
    %94addedMerge1=mergepred i32  %69 %94
    %96=add ptr  1 %.073
    %97=storei i16 pred %94addedMerge1 %.215 %.073
    %98=add i32  %.017 -1
    %99=sgt i32  %98 0
    %100=loopout reverse i32 pred %99 %.2
    %101=loopout reverse i16 pred %99 %.215
    %102=loopout reverse i32 pred %99 %97
    %brsyi21=br i1 %99 label %37 label %._crit_edge

56:
    %57=band i32  %51 15
    %brsyi7=br label %64

._crit_edge:
    %brsyi22=br label %Flow4

@adpcm_decoder end
