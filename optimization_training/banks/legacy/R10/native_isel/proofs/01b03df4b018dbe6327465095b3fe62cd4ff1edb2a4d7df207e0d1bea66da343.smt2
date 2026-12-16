(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv11 32)) (_ bv11 64)))))
(check-sat)
