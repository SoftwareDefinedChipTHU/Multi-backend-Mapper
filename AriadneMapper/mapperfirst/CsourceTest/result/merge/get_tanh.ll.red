def i32 @get_tanh with params: ptr %0, ptr %1, params end
entry:
    %1=loadi ptr  2
    %0=loadi ptr  1
    %3=gen i32 pred 1 0
    %brsyi0=br label %4

4:
    %5=philoopdata ptr pred %30 %1 %5
    %6=philoopdata ptr pred %30 %0 %6
    %.011=philoopdata i32 pred %30 %3 %29
    %7=philoopcontrol i32 pred %30 1 %28
    %8=philoopcontrol i32 pred %30 1 %11
    %10=add ptr  %.011 %5
    %11=loadi i32 pred %8 %10
    %13=add ptr  %11 %6
    %14=loadi f32 pred %7 %13
    %16addedfsub=fsub f64  %14 1.0
    %16=slt f64  %16addedfsub 0.0
    %17=loopout f32 pred %16 %14
    %18=loopout f64 pred %16 %14
    %brsyi1=br i1 %16 label %19 label %27

27:
    %.0=phibranchdata f32 pred %16 %25 1.0
    %28=storei f32  %.0 %13
    %29=add i32  %.011 1
    %30=slt i32  %29 1000
    %brsyi3=br i1 %30 label %4 label %33

19:
    %20=fmul f32  %17 %17
    %22=fadd f64  %20 19.523810000000001
    %23=fmul f64  %22 %18
    %t38=fmul f64  %23 %18
    %24=fadd f64  %t38 3.7047620000000001
    %25=fmul f64  %24 %18
    %brsyi2=br label %27

33:

@get_tanh end
