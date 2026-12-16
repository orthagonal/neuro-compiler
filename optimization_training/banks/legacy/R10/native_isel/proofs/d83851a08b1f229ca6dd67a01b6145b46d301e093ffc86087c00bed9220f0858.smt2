(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv0 32)) (_ bv0 64)))))
(check-sat)
