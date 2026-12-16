(set-logic QF_BV)
(declare-fun v0 () (_ BitVec 64))
(assert (not (= (bvadd (bvadd v0 (_ bv11400714785074694791 64)) (_ bv14029467366897019727 64)) (bvadd v0 (_ bv6983438078262162902 64)))))
(check-sat)
