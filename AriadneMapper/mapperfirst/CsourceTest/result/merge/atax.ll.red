@A=20x20xi32
def i32 @atax with params: ptr %0, ptr %1, ptr %2, params end
entry:
    %2=loadi ptr  403
    %1=loadi ptr  402
    %0=loadi ptr  401
    %4=gen i32 pred 1 0
    %brsyi0=br label %5

5:
    %6=philoopdata ptr pred %55 %2 %6
    %7=philoopdata ptr pred %55 %0 %7
    %8=philoopdata ptr pred %55 %1 %8
    %.025=philoopdata i32 pred %55 %4 %54
    %9=philoopcontrol i32 pred %55 1 %51
    %10=philoopcontrol i32 pred %55 1 %53
    %11=gen i32 pred %.025 0
    %12=gen i32 pred %.025 0
    %14=add ptr  %.025 %6
    %15=loadi i32 pred %10 %14
    %brsyi1=br label %16

16:
    %.03=philoopdata i32 pred %30 %15 %28
    %17=philoopdata i64 pred %30 %.025 %17
    %18=philoopdata ptr pred %30 %7 %18
    %.011=philoopdata i32 pred %30 %12 %29
    %19=philoopcontrol i32 pred %30 %.025 %26
    %20=philoopcontrol i32 pred %30 %9 %24
    %mulsyi8=mul ptr  %17 20
    %21=add ptr  1 %mulsyi8
    %23=add ptr  %.011 %21
    %24=loadi i32 pred %20 %23
    %25=add ptr  %.011 %18
    %26=loadi i32 pred %19 %25
    %27=mul i32  %24 %26
    %28=add i32  %.03 %27
    %29=add i32  %.011 1
    %30=slt i32  %29 20
    %31=loopout reverse ptr pred %30 %21
    %32=loopout reverse i32 pred %30 %28
    %33=loopout reverse i32 pred %30 %24
    %brsyi3=br i1 %30 label %16 label %.preheader

.preheader:
    %brsyi2=br label %35

35:
    %36=philoopdata ptr pred %50 %8 %36
    %37=philoopdata ptr pred %50 %31 %37
    %38=philoopdata i32 pred %50 %32 %38
    %.14=philoopdata i32 pred %50 %11 %49
    %39=philoopcontrol i32 pred %50 %.025 %48
    %40=philoopcontrol i32 pred %50 %33 %45
    %42=add ptr  %.14 %36
    %43=loadi i32 pred %39 %42
    %44=add ptr  %.14 %37
    %45=loadi i32 pred %40 %44
    %46=mul i32  %45 %38
    %47=add i32  %43 %46
    %48=storei i32 pred %43 %47 %42
    %49=add i32  %.14 1
    %50=slt i32  %49 20
    %51=loopout reverse i32 pred %50 %45
    %brsyi4=br i1 %50 label %35 label %52

52:
    %53=storei i32 pred %15 %32 %14
    %54=add i32  %.025 1
    %55=slt i32  %54 20
    %brsyi5=br i1 %55 label %5 label %58

58:

@atax end
