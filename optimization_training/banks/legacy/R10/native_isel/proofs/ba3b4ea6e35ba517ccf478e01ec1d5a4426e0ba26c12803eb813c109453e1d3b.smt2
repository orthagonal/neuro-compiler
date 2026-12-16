(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv24 32)) (_ bv24 64)))))
(check-sat)
