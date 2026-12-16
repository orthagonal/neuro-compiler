(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (bvsub (_ bv64 32) (_ bv31 32))) (_ bv33 64)))))
(check-sat)
