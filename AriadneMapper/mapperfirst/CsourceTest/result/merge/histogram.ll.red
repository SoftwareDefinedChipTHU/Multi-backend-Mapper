def i32 @histogram with params: ptr %0, ptr %1, ptr %2, i32 %3, params end
entry:
    %3=loadi i32  4
    %2=loadi ptr  3
    %1=loadi ptr  2
    %0=loadi ptr  1
    %5=slt i32  0 %3
    %6=loopout i32 pred %5 0
    %7=loopout ptr pred %5 %0
    %8=loopout ptr pred %5 %2
    %9=loopout ptr pred %5 %1
    %10=loopout i32 pred %5 %3
    %11=gen i32 pred 1 1
    %13=bor i32 pred %5 %11 0
    %14=gen i32 pred 1 1
    %16=bor i32 pred %5 %14 0
    %17=gen i32 pred 1 1
    %19=bor i32 pred %5 %17 0
    %brsyi0=br i1 %5 label %.lr.ph label %Flow

Flow:
    %brsyi2=br label %46

.lr.ph:
    %brsyi1=br label %23

46:

23:
    %24=philoopdata ptr pred %42 %7 %24
    %25=philoopdata ptr pred %42 %8 %25
    %26=philoopdata ptr pred %42 %9 %26
    %27=philoopdata i32 pred %42 %10 %27
    %.01=philoopdata i32 pred %42 %6 %41
    %28=philoopcontrol i32 pred %42 %19 %38
    %29=philoopcontrol i32 pred %42 %16 %40
    %30=philoopcontrol i32 pred %42 %13 %33
    %32=add ptr  %.01 %24
    %33=loadi i32 pred %30 %32
    %35=add ptr  %33 %25
    %36=loadi f32 pred %29 %35
    %37=add ptr  %.01 %26
    %38=loadi f32 pred %28 %37
    %39=fadd f32  %36 %38
    %40=storei f32 pred %36 %39 %35
    %41=add i32  %.01 1
    %42=slt i32  %41 %27
    %brsyi3=br i1 %42 label %23 label %._crit_edge

._crit_edge:
    %brsyi4=br label %Flow

@histogram end
