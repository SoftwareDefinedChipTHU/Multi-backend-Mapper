@A=10x10xi32
@B=10x10xi32
@tmp=10x10xi32
@D=10x10xi32
@C=10x10xi32
def i32 @kernel_2mm with params: i32 %0, i32 %1, params end
entry:
    %1=loadi i32  502
    %0=loadi i32  501
    %3=gen i32 pred 1 0
    %4=gen i32 pred 1 0
    %brsyi0=br label %.preheader3

.preheader3:
    %5=philoopdata i32 pred %44 %0 %5
    %.024=philoopdata i32 pred %44 %3 %43
    %6=philoopcontrol i32 pred %44 1 %41
    %7=gen i32 pred %.024 0
    %brsyi1=br label %.preheader2

.preheader2:
    %8=philoopdata i32 pred %40 %.024 %8
    %9=philoopdata i32 pred %40 %5 %9
    %.033=philoopdata i32 pred %40 %7 %39
    %10=philoopcontrol i32 pred %40 %6 %38
    %11=gen i32 pred %.033 0
    %brsyi3=br label %12

12:
    %.012=philoopdata i32 pred %31 %11 %29
    %13=philoopdata i32 pred %31 %8 %13
    %14=philoopdata i32 pred %31 %9 %14
    %15=philoopdata i32 pred %31 %.033 %15
    %.051=philoopdata i32 pred %31 %11 %30
    %16=philoopcontrol i32 pred %31 %.033 %27
    %17=philoopcontrol i32 pred %31 %.033 %22
    %mulsyi13=mul ptr  %13 10
    %19=add ptr  1 %mulsyi13
    %21=add ptr  %.051 %19
    %22=loadi i32 pred %17 %21
    %23=mul i32  %14 %22
    %mulsyi15=mul ptr  %.051 10
    %24=add ptr  101 %mulsyi15
    %26=add ptr  %15 %24
    %27=loadi i32 pred %16 %26
    %28=mul i32  %23 %27
    %29=add i32  %.012 %28
    %30=add i32  %.051 1
    %31=slt i32  %30 10
    %32=loopout reverse i64 pred %31 %13
    %33=loopout reverse i64 pred %31 %15
    %34=loopout reverse i32 pred %31 %29
    %brsyi4=br i1 %31 label %12 label %35

35:
    %mulsyi17=mul ptr  %32 10
    %36=add ptr  201 %mulsyi17
    %37=add ptr  %33 %36
    %38=storei i32 pred %10 %34 %37
    %39=add i32  %.033 1
    %40=slt i32  %39 10
    %41=loopout reverse i32 pred %40 %38
    %brsyi5=br i1 %40 label %.preheader2 label %42

42:
    %43=add i32  %.024 1
    %44=slt i32  %43 10
    %45=loopout reverse i32 pred %44 %41
    %brsyi6=br i1 %44 label %.preheader3 label %.preheader1

.preheader1:
    %brsyi2=br label %.preheader

.preheader:
    %46=philoopdata i32 pred %86 %1 %46
    %.18=philoopdata i32 pred %86 %4 %85
    %47=philoopcontrol i32 pred %86 %45 %83
    %48=gen i32 pred %.18 0
    %brsyi7=br label %49

49:
    %50=philoopdata i32 pred %82 %.18 %50
    %51=philoopdata i32 pred %82 %46 %51
    %.047=philoopdata i32 pred %82 %48 %81
    %52=philoopcontrol i32 pred %82 %.18 %80
    %53=philoopcontrol i32 pred %82 %47 %78
    %54=gen i32 pred %.047 0
    %mulsyi19=mul ptr  %50 10
    %56=add ptr  301 %mulsyi19
    %58=add ptr  %.047 %56
    %59=loadi i32 pred %52 %58
    %60=mul i32  %59 %51
    %brsyi8=br label %61

61:
    %.06=philoopdata i32 pred %76 %60 %74
    %62=philoopdata i64 pred %76 %50 %62
    %63=philoopdata i64 pred %76 %.047 %63
    %.165=philoopdata i32 pred %76 %54 %75
    %64=philoopcontrol i32 pred %76 %.047 %72
    %65=philoopcontrol i32 pred %76 %53 %69
    %mulsyi21=mul ptr  %62 10
    %66=add ptr  201 %mulsyi21
    %68=add ptr  %.165 %66
    %69=loadi i32 pred %65 %68
    %mulsyi23=mul ptr  %.165 10
    %70=add ptr  401 %mulsyi23
    %71=add ptr  %63 %70
    %72=loadi i32 pred %64 %71
    %73=mul i32  %69 %72
    %74=add i32  %.06 %73
    %75=add i32  %.165 1
    %76=slt i32  %75 10
    %77=loopout reverse i32 pred %76 %74
    %78=loopout reverse i32 pred %76 %69
    %brsyi9=br i1 %76 label %61 label %79

79:
    %80=storei i32 pred %59 %77 %58
    %81=add i32  %.047 1
    %82=slt i32  %81 10
    %83=loopout reverse i32 pred %82 %78
    %brsyi10=br i1 %82 label %49 label %84

84:
    %85=add i32  %.18 1
    %86=slt i32  %85 10
    %brsyi11=br i1 %86 label %.preheader label %88

88:

@kernel_2mm end
