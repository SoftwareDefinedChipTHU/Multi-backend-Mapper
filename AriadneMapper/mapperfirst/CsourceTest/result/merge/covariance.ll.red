@data=32x32xi32
@mean=32xi32
@symmat=32x32xi32
def i32 @covariance with params: i32 %0, params end
entry:
    %2=gen i32 pred 1 0
    %3=gen i32 pred 1 0
    %4=gen i32 pred 1 0
    %brsyi0=br label %.preheader5

.preheader5:
    %.033=philoopdata i32 pred %27 %2 %26
    %5=philoopcontrol i32 pred %27 1 %25
    %6=philoopcontrol i32 pred %27 1 %21
    %7=gen i32 pred %.033 0
    %brsyi1=br label %8

8:
    %.02=philoopdata i32 pred %18 %7 %16
    %9=philoopdata i32 pred %18 %.033 %9
    %.011=philoopdata i32 pred %18 %7 %17
    %10=philoopcontrol i32 pred %18 %6 %15
    %mulsyi15=mul ptr  %.011 32
    %12=add ptr  1 %mulsyi15
    %14=add ptr  %9 %12
    %15=loadi i32 pred %10 %14
    %16=add i32  %.02 %15
    %17=add i32  %.011 1
    %18=slt i32  %17 32
    %20=loopout reverse i32 pred %18 %16
    %21=loopout reverse i32 pred %18 %15
    %brsyi3=br i1 %18 label %8 label %22

22:
    %23=div i32  %20 32
    %24=add merged 2 ptr  mergepred %18 preverse 0 1025 %9
    %25=storei i32 pred %5 %23 %24
    %26=add i32  %.033 1
    %27=slt i32  %26 32
    %28=loopout reverse i32 pred %27 %21
    %29=loopout reverse i32 pred %27 %25
    %brsyi4=br i1 %27 label %.preheader5 label %.preheader4

.preheader4:
    %brsyi2=br label %.preheader3

.preheader3:
    %.125=philoopdata i32 pred %52 %3 %51
    %30=philoopcontrol i32 pred %52 %29 %49
    %31=philoopcontrol i32 pred %52 %28 %48
    %32=gen i32 pred %.125 0
    %brsyi5=br label %33

33:
    %34=philoopdata i32 pred %47 %.125 %34
    %.144=philoopdata i32 pred %47 %32 %46
    %35=philoopcontrol i32 pred %47 %30 %43
    %36=philoopcontrol i32 pred %47 %31 %45
    %mulsyi17=mul ptr  %34 32
    %38=add ptr  1 %mulsyi17
    %40=add ptr  %.144 %38
    %41=loadi i32 pred %36 %40
    %42=add ptr  1025 %.144
    %43=loadi i32 pred %35 %42
    %44=sub i32  %41 %43
    %45=storei i32 pred %41 %44 %40
    %46=add i32  %.144 1
    %47=slt i32  %46 32
    %48=loopout reverse i32 pred %47 %45
    %49=loopout reverse i32 pred %47 %43
    %brsyi7=br i1 %47 label %33 label %50

50:
    %51=add i32  %.125 1
    %52=slt i32  %51 32
    %53=loopout reverse i32 pred %52 %48
    %brsyi8=br i1 %52 label %.preheader3 label %.preheader2

.preheader2:
    %brsyi6=br label %.preheader1

.preheader1:
    %.059=philoopdata i32 pred %92 %4 %91
    %55=philoopcontrol i32 pred %92 %53 %89
    %brsyi9=br label %.preheader

.preheader:
    %56=philoopdata i32 pred %88 %.059 %56
    %.068=philoopdata i32 pred %88 %.059 %87
    %57=philoopcontrol i32 pred %88 %.059 %86
    %58=philoopcontrol i32 pred %88 %55 %79
    %59=gen i32 pred %.068 0
    %brsyi10=br label %60

60:
    %.17=philoopdata i32 pred %75 %59 %73
    %61=philoopdata i32 pred %75 %56 %61
    %62=philoopdata i32 pred %75 %.068 %62
    %.26=philoopdata i32 pred %75 %59 %74
    %63=philoopcontrol i32 pred %75 %58 %71addedMerge1
    %mulsyi19=mul ptr  %.26 32
    %65=add ptr  1 %mulsyi19
    %67=add ptr  %61 %65
    %68=loadi i32 pred %63 %67
    %70=add ptr  %62 %65
    %71=loadi i32 pred %63 %70
    %71addedMerge1=mergepred i32  %68 %71
    %72=mul i32  %68 %71
    %73=add i32  %.17 %72
    %74=add i32  %.26 1
    %75=slt i32  %74 32
    %78=loopout reverse i32 pred %75 %73
    %79=loopout reverse i32 pred %75 %71addedMerge1
    %brsyi11=br i1 %75 label %60 label %80

80:
    %mulsyi22=mul merged 1 ptr  mergepred %75 preverse 0 %61 32
    %81=add ptr  1057 %mulsyi22
    %82=add merged 1 ptr  mergepred %75 preverse 0 %62 %81
    %83=storei i32 pred %57 %78 %82
    %mulsyi24=mul merged 1 ptr  mergepred %75 preverse 0 %62 32
    %84=add ptr  1057 %mulsyi24
    %85=add merged 1 ptr  mergepred %75 preverse 0 %61 %84
    %86=storei i32 pred %83 %78 %85
    %87=add i32  %.068 1
    %88=slt i32  %87 32
    %89=loopout reverse i32 pred %88 %79
    %brsyi12=br i1 %88 label %.preheader label %90

90:
    %91=add i32  %.059 1
    %92=slt i32  %91 32
    %brsyi13=br i1 %92 label %.preheader1 label %94

94:

@covariance end
