(set-logic QF_BV)
(declare-fun v0 () (_ BitVec 64))
(assert (not (= (bvmul (bvmul v0 (_ bv11400714785074694791 64)) (_ bv14029467366897019727 64)) (bvmul v0 (_ bv16065284355873402025 64)))))
(check-sat)
